// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "precomp.h"
#include <crtdbg.h>
#include <ostream>
#include <commctrl.h>
#include <tchar.h>
#include <memory>
#include <algorithm>
#include <map>
#include "zip_wide_extended_layout.h"
#include "zip_wide_payload.h"
#include "spl_zlib.h"
#include "spl_crypt.h"
#include "../../common/crc32.h"
#include "../../common/win32_long_path.h"

#include "spl_com.h"
#include "spl_base.h"
#include "spl_gen.h"
#include "spl_arc.h"
#include "spl_menu.h"
#include "dbg.h"

#include "array2.h"

#include "selfextr/comdefs.h"

#include "config.h"
#include "typecons.h"
#include "zip.rh2"
#include "chicon.h"
#include "common.h"
#include "list.h"
#include "add_del.h"

DWORD CZipList::OpenWideArchive(const WCHAR* path)
{
    if (!path || !*path)
        return ERROR_INVALID_PARAMETER;
    if (ZipFile || !ReadOnlyWide)
        return ERROR_INVALID_STATE;

    std::wstring extended;
    DWORD error = ERROR_SUCCESS;
    if (!Salamander::TryMakeExtendedLengthPath(path, extended, error))
        return error;

    HANDLE handle = CreateFileW(extended.c_str(), GENERIC_READ, FILE_SHARE_READ,
                                 NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (handle == INVALID_HANDLE_VALUE)
        return GetLastError();
    return AdoptWideArchive(handle);
}

DWORD CZipList::AdoptWideArchive(HANDLE owned)
{
    if (owned == INVALID_HANDLE_VALUE)
        return ERROR_INVALID_HANDLE;
    if (ZipFile || !ReadOnlyWide)
    {
        CloseHandle(owned);
        return ERROR_INVALID_STATE;
    }
    auto* file = static_cast<CFile*>(calloc(1, sizeof(CFile)));
    if (!file)
    {
        CloseHandle(owned);
        return ERROR_NOT_ENOUGH_MEMORY;
    }
    file->File = owned;
    ZipFile = file;
    DWORD error = ERROR_SUCCESS;
    file->InputBuffer = static_cast<char*>(malloc(INPUT_BUFFER_SIZE));

    LARGE_INTEGER size;
    if (!GetFileSizeEx(file->File, &size))
        return GetLastError();
    if (size.QuadPart == 0)
        return ERROR_BAD_FORMAT;
    file->Size = size.QuadPart;

    SetLastError(ERROR_SUCCESS);
    const int result = CheckZip();
    if (result == IDS_NODISPLAY)
    {
        error = GetLastError();
        return error ? error : ERROR_READ_FAULT;
    }
    if (result == IDS_ERRMULTIVOL || result == IDS_UNSUP_CD_ENCRYPTION)
        return ERROR_NOT_SUPPORTED;
    if (result == IDS_LOWMEM)
        return ERROR_NOT_ENOUGH_MEMORY;
    if (result || (!Zip64 && (EOCentrDir.DiskNum == 0xFFFF || EOCentrDir.StartDisk == 0xFFFF ||
                             EOCentrDir.CentrDirSize == 0xFFFFFFFF || EOCentrDir.CentrDirOffs == 0xFFFFFFFF)))
        return ERROR_BAD_FORMAT;
    if (CentralEntryCount > MAXDWORD)
        return ERROR_NOT_SUPPORTED;
    return ERROR_SUCCESS;
}

namespace
{
struct CentralHeaderBuffer
{
    CFileHeader Header;
    char Tail[MAX_HEADER_SIZE - sizeof(CFileHeader)];
};

// Both listing and extraction preflight must use the identical interpretation
// of the central row. The name remains owned by the caller for this callback.
DWORD DescribeWideMember(CZipList& zip, CFileHeader& header, DWORD index,
                         std::wstring& name, CFileInfo& info,
                         SalamanderSdk::UnicodeArchiveMemberV1& member)
{
    if (!zip.ReadStoredNameW(header, name))
        return ERROR_NO_UNICODE_TRANSLATION;
    const DWORD attributes = header.ExternAttr;
    if (!zip.ProcessHeader(&header, &info) || info.StartDisk != 0)
        return ERROR_BAD_FORMAT;
    member = {};
    member.Size = sizeof(member);
    member.Index = index;
    member.Path = name.c_str();
    member.UnpackedSize = info.Size;
    member.PackedSize = info.CompSize;
    member.PackedSizeDefined = TRUE;
    member.Attributes = attributes;
    member.AttributesDefined = TRUE;
    member.IsDirectory = info.IsDir || name.back() == L'/' || name.back() == L'\\';
    member.IsEncrypted = (header.Flag & GPF_ENCRYPTED) != 0;
    FILETIME localTime;
    member.LastWriteDefined = DosDateTimeToFileTime(header.Date, header.Time, &localTime) &&
                              LocalFileTimeToFileTime(&localTime, &member.LastWrite);
    return ERROR_SUCCESS;
}

bool SameWideMember(const SalamanderSdk::UnicodeArchiveMemberV1& a,
                    const SalamanderSdk::UnicodeArchiveMemberV1& b)
{
    return a.Index == b.Index && wcscmp(a.Path, b.Path) == 0 &&
           a.UnpackedSize == b.UnpackedSize && a.IsDirectory == b.IsDirectory &&
           a.IsEncrypted == b.IsEncrypted && a.IsAnti == b.IsAnti &&
           a.PackedSizeDefined == b.PackedSizeDefined &&
           (!a.PackedSizeDefined || a.PackedSize == b.PackedSize) &&
           a.LastWriteDefined == b.LastWriteDefined &&
           (!a.LastWriteDefined || CompareFileTime(&a.LastWrite, &b.LastWrite) == 0) &&
           a.AttributesDefined == b.AttributesDefined &&
           (!a.AttributesDefined || a.Attributes == b.Attributes);
}
} // namespace

DWORD CZipList::ListMembersW(const WCHAR* path, SalamanderSdk::UnicodeArchiveMemberSinkV1 sink, void* context,
                             WideNativeMemberSink nativeSink, bool* opened)
{
    if (opened)
        *opened = false;
    if ((!sink && !nativeSink) || (sink && nativeSink))
        return ERROR_INVALID_PARAMETER;
    const DWORD openError = OpenWideArchive(path);
    if (openError != ERROR_SUCCESS)
        return openError;
    if (opened)
        *opened = true;
    return VisitOpenedWideMembers(sink, context, nativeSink);
}

DWORD CZipList::VisitOpenedWideMembers(SalamanderSdk::UnicodeArchiveMemberSinkV1 sink, void* context,
                                       WideNativeMemberSink nativeSink)
{
    if (!ZipFile || !ReadOnlyWide || (!sink && !nativeSink) || (sink && nativeSink))
        return ERROR_INVALID_PARAMETER;

    const std::unique_ptr<CentralHeaderBuffer> buffer(new CentralHeaderBuffer);
    if (!buffer)
        return ERROR_NOT_ENOUGH_MEMORY;
    QWORD offset = CentrDirOffs + ExtraBytes;
    const QWORD end = offset + CentrDirSize;
    DWORD index = 0;
    while (offset != end)
    {
        if (index >= CentralEntryCount || end - offset < sizeof(CFileHeader))
            return ERROR_BAD_FORMAT;
        CFileHeader& header = buffer->Header;
        const int headerResult = ReadCentralHeader(&header, &offset, NULL);
        if (headerResult == IDS_NODISPLAY)
            return GetLastError();
        if (headerResult || offset > end)
            return ERROR_BAD_FORMAT;

        std::wstring name;
        CFileInfo info;
        SalamanderSdk::UnicodeArchiveMemberV1 member{};
        const DWORD memberError = DescribeWideMember(*this, header, index++, name, info, member);
        if (memberError != ERROR_SUCCESS)
            return memberError;
        const BOOL accepted = nativeSink
            ? nativeSink(context, &member, info.FileAttr, info.LastWrite, (header.Version >> 8) == HS_UNIX)
            : sink(context, &member);
        if (!accepted)
            return ERROR_CANCELLED;
    }
    return index == CentralEntryCount ? ERROR_SUCCESS : ERROR_BAD_FORMAT;
}

// Internal first stage only: prepare all selected ranges on the SAME retained
// read handle before a decoder can emit anything. The host owns the output
// staging and publication; this reader never opens a destination.
DWORD CZipList::PrepareWideExtraction(const WCHAR* path,
                                      const SalamanderSdk::UnicodeArchiveMemberV1* expected,
                                      DWORD count, std::vector<WideExtractionMember>& output,
                                      WideProgress progress, void* progressContext)
{
    if (!path || !*path)
        return ERROR_INVALID_PARAMETER;
    return PrepareWideExtractionImpl(path, expected, count, output, progress, progressContext, false);
}

DWORD CZipList::PrepareWideExtractionImpl(const WCHAR* path,
    const SalamanderSdk::UnicodeArchiveMemberV1* expected, DWORD count,
    std::vector<WideExtractionMember>& output, WideProgress progress,
    void* progressContext, bool mutation)
{
    if (!expected || !count || !output.empty())
        return ERROR_INVALID_PARAMETER;
    if (progress && !progress(progressContext, 0))
        return ERROR_CANCELLED;
    std::map<DWORD, const SalamanderSdk::UnicodeArchiveMemberV1*> selection;
    for (DWORD i = 0; i < count; ++i)
    {
        const auto& wanted = expected[i];
        if (wanted.Size != sizeof(wanted) || !wanted.Path || !*wanted.Path ||
            (!mutation && wanted.IsDirectory) || wanted.IsAnti || !selection.emplace(wanted.Index, &wanted).second)
            return ERROR_INVALID_DATA;
    }

    if (mutation)
    {
        if (!ZipFile || !ReadOnlyWide || path || count != CentralEntryCount)
            return ERROR_INVALID_STATE;
    }
    else
    {
        const DWORD openError = OpenWideArchive(path);
        if (openError != ERROR_SUCCESS)
            return openError;
    }
    if (count > CentralEntryCount || selection.rbegin()->first >= CentralEntryCount)
        return ERROR_INVALID_DATA;

    const std::unique_ptr<CentralHeaderBuffer> buffer(new CentralHeaderBuffer);
    std::vector<WideExtractionMember> candidate;
    candidate.reserve(count);
    const QWORD centralStart = CentrDirOffs + ExtraBytes;
    const QWORD centralEnd = centralStart + CentrDirSize;
    QWORD offset = centralStart;
    DWORD index = 0;
    while (offset != centralEnd)
    {
        if (progress && index % 128u == 0 && !progress(progressContext, 0))
            return ERROR_CANCELLED;
        if (index >= CentralEntryCount || offset > centralEnd || centralEnd - offset < sizeof(CFileHeader))
            return ERROR_BAD_FORMAT;
        CFileHeader& header = buffer->Header;
        const int headerResult = ReadCentralHeader(&header, &offset, NULL);
        if (headerResult == IDS_NODISPLAY)
        {
            const DWORD error = GetLastError();
            return error ? error : ERROR_READ_FAULT;
        }
        if (headerResult || offset > centralEnd)
            return ERROR_BAD_FORMAT;

        std::wstring name;
        CFileInfo info;
        SalamanderSdk::UnicodeArchiveMemberV1 member{};
        const DWORD memberError = DescribeWideMember(*this, header, index, name, info, member);
        if (memberError != ERROR_SUCCESS)
            return memberError;
        const auto selected = selection.find(index++);
        if (selected == selection.end())
            continue;
        if (!SameWideMember(*selected->second, member) || (!mutation && member.IsDirectory) || member.IsAnti)
            return ERROR_INVALID_DATA;
        const DWORD unixType = (member.Attributes >> 16) & 0170000u;
        if ((member.Attributes & FILE_ATTRIBUTE_REPARSE_POINT) ||
            ((header.Version >> 8) == HS_UNIX && unixType != 0 && unixType != 0100000u &&
             !(mutation && member.IsDirectory && unixType == 0040000u)))
            return ERROR_NOT_SUPPORTED;

        // The fixed header, raw name, extra fields and optional descriptor
        // must all remain before the central directory on this read handle.
        const QWORD localOffset = info.LocHeaderOffs;
        if (localOffset < ExtraBytes || localOffset > centralStart ||
            centralStart - localOffset < sizeof(CLocalFileHeader))
            return ERROR_BAD_FORMAT;
        CLocalFileHeader local{};
        ZipFile->FilePointer = localOffset;
        if (Read(ZipFile, &local, sizeof(local), NULL, NULL))
        {
            const DWORD error = GetLastError();
            return error ? error : ERROR_READ_FAULT;
        }
        if (local.Signature != SIG_LOCALFH || local.NameLen != header.NameLen ||
            local.NameLen > centralStart - localOffset - sizeof(local))
            return ERROR_BAD_FORMAT;
        std::string localName(local.NameLen, '\0');
        if (Read(ZipFile, localName.data(), local.NameLen, NULL, NULL))
        {
            const DWORD error = GetLastError();
            return error ? error : ERROR_READ_FAULT;
        }

        if (local.ExtraLen > centralStart - localOffset - sizeof(local) - local.NameLen)
            return ERROR_BAD_FORMAT;
        std::string localExtra(local.ExtraLen, '\0');
        if (local.ExtraLen && Read(ZipFile, localExtra.data(), local.ExtraLen, NULL, NULL))
        {
            const DWORD error = GetLastError();
            return error ? error : ERROR_READ_FAULT;
        }

        ZipWide::MemberLayout central{header.Flag, header.Method, header.Crc, info.CompSize, info.Size,
            {reinterpret_cast<const char*>(&header + 1), header.NameLen}};
        ZipWide::MemberLayout localLayout{local.Flag, local.Method, local.Crc,
            local.CompSize, local.Size, localName};
        ZipWide::AesMember aes{};
        if (header.Method == CM_AES)
        {
            if (!(header.Flag & GPF_ENCRYPTED) || local.Method != CM_AES)
                return ERROR_BAD_FORMAT;
            const auto centralExtra = std::string_view(reinterpret_cast<const char*>(&header + 1) + header.NameLen, header.ExtraLen);
            auto status = ZipWide::ParseAesMember(centralExtra, aes);
            if (status != ZipWide::LayoutResult::Valid)
                return status == ZipWide::LayoutResult::Unsupported ? ERROR_NOT_SUPPORTED : ERROR_BAD_FORMAT;
            ZipWide::AesMember localAes{};
            status = ZipWide::ParseAesMember(localExtra, localAes);
            if (status != ZipWide::LayoutResult::Valid)
                return status == ZipWide::LayoutResult::Unsupported ? ERROR_NOT_SUPPORTED : ERROR_BAD_FORMAT;
            if (aes.Version != localAes.Version || aes.Strength != localAes.Strength || aes.Method != localAes.Method ||
                (aes.Version == 2 && (header.Crc != 0 || local.Crc != 0)))
                return ERROR_BAD_FORMAT;
            central.Method = localLayout.Method = static_cast<std::uint16_t>(aes.Method);
        }
        ZipWide::ExtendedLayout resolved{};
        const bool centralZip64Sizes = header.CompSize == 0xffffffffu || header.Size == 0xffffffffu;
        const auto layout = ZipWide::ResolveExtendedLayout(central, localLayout, localExtra, centralZip64Sizes,
                                                           ExtraBytes, localOffset, centralStart, resolved, true,
                                                           aes.Version ? aes.Overhead() : 0);
        if (layout != ZipWide::LayoutResult::Valid)
            return layout == ZipWide::LayoutResult::Unsupported ? ERROR_NOT_SUPPORTED : ERROR_BAD_FORMAT;
        QWORD recordEnd = resolved.PayloadEnd;
        if (resolved.Descriptor)
        {
            char descriptor[24];
            const QWORD available = centralStart - recordEnd;
            const auto length = static_cast<unsigned>(available < sizeof(descriptor) ? available : sizeof(descriptor));
            if (length < (resolved.Descriptor64 ? 20u : 12u))
                return ERROR_BAD_FORMAT;
            ZipFile->FilePointer = recordEnd;
            if (Read(ZipFile, descriptor, length, NULL, NULL))
            {
                const DWORD error = GetLastError();
                return error ? error : ERROR_READ_FAULT;
            }
            std::uint32_t consumed = 0;
            if (!ZipWide::ValidateDescriptor(central, resolved.Descriptor64, {descriptor, length}, consumed))
                return ERROR_BAD_FORMAT;
            recordEnd += consumed;
        }
        const bool encrypted = (header.Flag & GPF_ENCRYPTED) != 0;
        if (encrypted && !aes.Version && resolved.Descriptor && local.Time != header.Time)
            return ERROR_BAD_FORMAT;
        const auto check = static_cast<unsigned char>(resolved.Descriptor ? local.Time >> 8 : header.Crc >> 24);
        candidate.push_back({member.Index, localOffset, resolved.DataOffset, recordEnd,
                             info.CompSize, info.Size, header.Crc, central.Method, encrypted, check, aes.Version, aes.Strength});
    }
    if (index != CentralEntryCount || candidate.size() != count)
        return ERROR_BAD_FORMAT;
    std::sort(candidate.begin(), candidate.end(), [](const auto& a, const auto& b) {
        return a.HeaderOffset < b.HeaderOffset;
    });
    for (std::size_t i = 1; i < candidate.size(); ++i)
        if (candidate[i].HeaderOffset < candidate[i - 1].RecordEnd)
            return ERROR_BAD_FORMAT;
    std::sort(candidate.begin(), candidate.end(), [](const auto& a, const auto& b) {
        return a.Index < b.Index;
    });
    if (progress && !progress(progressContext, 0))
        return ERROR_CANCELLED;
    output.swap(candidate);
    return ERROR_SUCCESS;
}

// Mutation shares the strict local/central/descriptor preflight with extraction.
// Retained members are copied as complete raw records (including compressed
// bytes, encryption headers, descriptors, extras and comments). No decode,
// re-encode or ANSI filename matching. Refuse layouts we cannot rewrite
// without losing unknown bytes or changing their offset interpretation.
DWORD CZipList::RewriteWideDeletion(HANDLE ownedSource, HANDLE writer,
    const SalamanderSdk::UnicodeArchiveMemberV1* snapshot, DWORD memberCount,
    const DWORD* selected, DWORD selectedCount, CSalamanderForOperationsAbstract* operations)
{
    const DWORD opened = AdoptWideArchive(ownedSource);
    if (opened != ERROR_SUCCESS)
        return opened;
    if (!operations || writer == INVALID_HANDLE_VALUE || !snapshot || !selected ||
        !selectedCount || selectedCount > memberCount || memberCount != CentralEntryCount)
        return ERROR_INVALID_PARAMETER;
    if (Zip64 || ExtraBytes || MultiVol || EOCentrDir.DiskNum || EOCentrDir.StartDisk ||
        memberCount >= 0xffffu || ZipFile->Size >= 0xffffffffu ||
        CentrDirOffs + CentrDirSize != EOCentrDirOffs)
        return ERROR_NOT_SUPPORTED;

    std::vector<bool> remove(memberCount, false);
    for (DWORD i = 0; i < memberCount; ++i)
        if (snapshot[i].Size != sizeof(snapshot[i]) || snapshot[i].Index != i ||
            !snapshot[i].Path || !*snapshot[i].Path)
            return ERROR_INVALID_DATA;
    for (DWORD i = 0; i < selectedCount; ++i)
    {
        const DWORD index = selected[i];
        if (index >= memberCount || remove[index] || snapshot[index].IsDirectory || snapshot[index].IsAnti)
            return ERROR_INVALID_DATA;
        remove[index] = true;
    }

    auto progress = [](void* context, int size) -> BOOL {
        return static_cast<CSalamanderForOperationsAbstract*>(context)->ProgressAddSize(size, TRUE);
    };
    operations->ProgressSetTotalSize(CQuadWord().SetUI64(ZipFile->Size), CQuadWord(-1, -1));
    std::vector<WideExtractionMember> records;
    DWORD error = PrepareWideExtractionImpl(nullptr, snapshot, memberCount, records,
                                            progress, operations, true);
    if (error != ERROR_SUCCESS)
        return error;
    std::sort(records.begin(), records.end(), [](const auto& a, const auto& b) {
        return a.HeaderOffset < b.HeaderOffset;
    });
    QWORD end = 0;
    for (const auto& record : records)
    {
        if (record.HeaderOffset != end || record.RecordEnd <= record.HeaderOffset)
            return ERROR_NOT_SUPPORTED; // gaps, prefix, overlapping or unowned data
        end = record.RecordEnd;
    }
    if (end != CentrDirOffs)
        return ERROR_NOT_SUPPORTED;

    // Validate every central header's representable offset before writing.
    // Even a small ZIP may use ZIP64 per-member offsets: refuse those until
    // a writer can patch their extra-field representation as well.
    struct CentralRecord { QWORD Offset; unsigned Size; };
    std::vector<CentralRecord> central;
    central.reserve(memberCount);
    const auto headerBuffer = std::make_unique<CentralHeaderBuffer>();
    QWORD offset = CentrDirOffs;
    for (DWORD index = 0; index < memberCount; ++index)
    {
        if (!progress(operations, 0))
            return ERROR_CANCELLED;
        const QWORD start = offset;
        unsigned length = 0;
        auto& header = headerBuffer->Header;
        if (ReadCentralHeader(&header, &offset, &length))
            return ERROR_BAD_FORMAT;
        if (header.LocHeaderOffs == 0xffffffffu || header.StartDisk ||
            header.CompSize == 0xffffffffu || header.Size == 0xffffffffu)
            return ERROR_NOT_SUPPORTED;
        central.push_back({start, length});
    }
    if (offset != EOCentrDirOffs)
        return ERROR_BAD_FORMAT;

    QWORD written = 0;
    auto write = [&](const void* bytes, DWORD size) -> DWORD {
        DWORD actual = 0;
        if (!WriteFile(writer, bytes, size, &actual, nullptr))
            return GetLastError();
        if (actual != size)
            return ERROR_WRITE_FAULT;
        written += actual;
        return ERROR_SUCCESS;
    };
    auto block = std::make_unique<char[]>(64 * 1024);
    auto copy = [&](QWORD start, QWORD length) -> DWORD {
        ZipFile->FilePointer = start;
        while (length)
        {
            const DWORD chunk = static_cast<DWORD>(length > 64 * 1024 ? 64 * 1024 : length);
            if (Read(ZipFile, block.get(), chunk, nullptr, nullptr))
            {
                const DWORD diagnostic = GetLastError();
                return diagnostic ? diagnostic : ERROR_READ_FAULT;
            }
            const DWORD result = write(block.get(), chunk);
            if (result != ERROR_SUCCESS)
                return result;
            if (!progress(operations, static_cast<int>(chunk)))
                return ERROR_CANCELLED;
            length -= chunk;
        }
        return ERROR_SUCCESS;
    };

    std::vector<DWORD> newOffsets(memberCount, 0);
    for (const auto& record : records)
    {
        if (remove[record.Index])
            continue;
        if (written >= 0xffffffffu)
            return ERROR_NOT_SUPPORTED;
        newOffsets[record.Index] = static_cast<DWORD>(written);
        error = copy(record.HeaderOffset, record.RecordEnd - record.HeaderOffset);
        if (error != ERROR_SUCCESS)
            return error;
    }
    const QWORD centralStart = written;
    for (DWORD index = 0; index < memberCount; ++index)
    {
        if (remove[index])
            continue;
        auto& header = headerBuffer->Header;
        QWORD readOffset = central[index].Offset;
        unsigned length = 0;
        if (ReadCentralHeader(&header, &readOffset, &length) || length != central[index].Size)
            return ERROR_BAD_FORMAT;
        header.LocHeaderOffs = newOffsets[index];
        error = write(&header, length);
        if (error != ERROR_SUCCESS)
            return error;
        if (!progress(operations, 0))
            return ERROR_CANCELLED;
    }
    if (centralStart >= 0xffffffffu || written - centralStart >= 0xffffffffu)
        return ERROR_NOT_SUPPORTED;
    CEOCentrDirRecord eocd = EOCentrDir._EOCentrDirRecord;
    eocd.DiskTotalEntries = eocd.TotalEntries = static_cast<__UINT16>(memberCount - selectedCount);
    eocd.CentrDirOffs = static_cast<__UINT32>(centralStart);
    eocd.CentrDirSize = static_cast<__UINT32>(written - centralStart);
    error = write(&eocd, sizeof(eocd));
    if (error != ERROR_SUCCESS)
        return error;
    error = copy(EOCentrDirOffs + sizeof(eocd), eocd.CommentLen);
    if (error != ERROR_SUCCESS)
        return error;
    LARGE_INTEGER actualSize{};
    if (!GetFileSizeEx(writer, &actualSize))
        return GetLastError();
    if (actualSize.QuadPart < 0 || static_cast<QWORD>(actualSize.QuadPart) != written)
        return ERROR_WRITE_FAULT;
    return progress(operations, 0) ? ERROR_SUCCESS : ERROR_CANCELLED;
}

DWORD CZipList::RewriteWideAddition(HANDLE ownedArchive, HANDLE writer, HANDLE source,
    const WCHAR* member, int level, bool timeToNewest, CSalamanderForOperationsAbstract* operations)
{
    const DWORD opened = AdoptWideArchive(ownedArchive);
    if (opened != ERROR_SUCCESS)
        return opened;
    if (!operations || writer == INVALID_HANDLE_VALUE || source == INVALID_HANDLE_VALUE || !member || !*member)
        return ERROR_INVALID_PARAMETER;
    const auto memberCount = static_cast<DWORD>(CentralEntryCount);
    CEOCentrDirRecord end = EOCentrDir._EOCentrDirRecord;
    if (Zip64 || ExtraBytes || MultiVol || end.DiskNum || end.StartDisk ||
        memberCount >= 0xfffeu || ZipFile->Size >= 0xffffffffu ||
        CentrDirOffs + CentrDirSize != EOCentrDirOffs ||
        EOCentrDirOffs + sizeof(end) + end.CommentLen != ZipFile->Size)
        return ERROR_NOT_SUPPORTED;

    using SdkMember = SalamanderSdk::UnicodeArchiveMemberV1;
    struct Inventory
    {
        const WCHAR* Incoming;
        CSalamanderForOperationsAbstract* Operations;
        std::vector<std::wstring> Names;
        std::vector<SdkMember> Members;
        FILETIME Newest{};
        bool Collision = false;
    } inventory{member, operations, {}, {}};
    inventory.Names.reserve(memberCount);
    inventory.Members.reserve(memberCount);
    DWORD error = VisitOpenedWideMembers([](void* context, const SdkMember* existing) -> BOOL {
        auto& current = *static_cast<Inventory*>(context);
        const std::wstring_view path(existing->Path);
        const auto first = path.substr(0, path.find_first_of(L"/\\"));
        if (CompareStringOrdinal(first.data(), static_cast<int>(first.size()), current.Incoming, -1, TRUE) == CSTR_EQUAL)
        {
            current.Collision = true;
            return FALSE;
        }
        if (!current.Operations->ProgressAddSize(0, TRUE))
            return FALSE;
        current.Names.emplace_back(path);
        current.Members.push_back(*existing);
        if (!existing->IsDirectory && existing->LastWriteDefined &&
            CompareFileTime(&existing->LastWrite, &current.Newest) > 0)
            current.Newest = existing->LastWrite;
        return TRUE;
    }, &inventory);
    if (inventory.Collision)
        return ERROR_ALREADY_EXISTS;
    if (error != ERROR_SUCCESS)
        return error;

    if (memberCount)
    {
        for (DWORD i = 0; i < memberCount; ++i)
            inventory.Members[i].Path = inventory.Names[i].c_str();
        std::vector<WideExtractionMember> records;
        error = PrepareWideExtractionImpl(nullptr, inventory.Members.data(), memberCount, records,
            [](void* context, int size) -> BOOL {
                return static_cast<CSalamanderForOperationsAbstract*>(context)->ProgressAddSize(size, TRUE);
            }, operations, true);
        if (error != ERROR_SUCCESS)
            return error;
        std::sort(records.begin(), records.end(), [](const auto& a, const auto& b) {
            return a.HeaderOffset < b.HeaderOffset;
        });
        QWORD previous = 0;
        for (const auto& record : records)
        {
            if (record.HeaderOffset != previous || record.RecordEnd <= record.HeaderOffset)
                return ERROR_NOT_SUPPORTED;
            previous = record.RecordEnd;
        }
        if (previous != CentrDirOffs)
            return ERROR_NOT_SUPPORTED;
    }
    else if (CentrDirOffs != 0)
        return ERROR_NOT_SUPPORTED;

    const auto write = [&](const void* data, DWORD size) -> DWORD {
        DWORD actual = 0;
        if (!WriteFile(writer, data, size, &actual, nullptr))
            return GetLastError();
        return actual == size ? ERROR_SUCCESS : ERROR_WRITE_FAULT;
    };
    constexpr DWORD chunkSize = 64 * 1024;
    auto buffer = std::make_unique<char[]>(chunkSize);
    const auto copy = [&](QWORD start, QWORD length) -> DWORD {
        ZipFile->FilePointer = start;
        while (length)
        {
            if (!operations->ProgressAddSize(0, TRUE))
                return ERROR_CANCELLED;
            const auto chunk = static_cast<DWORD>(length > chunkSize ? chunkSize : length);
            if (Read(ZipFile, buffer.get(), chunk, nullptr, nullptr))
            {
                const DWORD failure = GetLastError();
                return failure ? failure : ERROR_READ_FAULT;
            }
            const DWORD written = write(buffer.get(), chunk);
            if (written != ERROR_SUCCESS)
                return written;
            length -= chunk;
        }
        return ERROR_SUCCESS;
    };

    error = copy(0, CentrDirOffs);
    if (error != ERROR_SUCCESS)
        return error;
    WideZipLocalMember added;
    error = WriteWideZipLocalMember(source, writer, member, level, CentrDirOffs, operations, added);
    if (error != ERROR_SUCCESS)
        return error;

    const QWORD size = CentrDirSize + sizeof(added.Header) + added.Name.size();
    const QWORD total = added.EndOffset + size + sizeof(end) + end.CommentLen;
    if (total >= 0xffffffffULL)
        return ERROR_FILE_TOO_LARGE;
    end.DiskTotalEntries = end.TotalEntries = static_cast<__UINT16>(memberCount + 1);
    end.CentrDirOffs = static_cast<__UINT32>(added.EndOffset);
    end.CentrDirSize = static_cast<__UINT32>(size);
    error = copy(CentrDirOffs, CentrDirSize);
    if (error == ERROR_SUCCESS)
        error = write(&added.Header, sizeof(added.Header));
    if (error == ERROR_SUCCESS)
        error = write(added.Name.data(), static_cast<DWORD>(added.Name.size()));
    if (error == ERROR_SUCCESS)
        error = write(&end, sizeof(end));
    if (error == ERROR_SUCCESS)
        error = copy(EOCentrDirOffs + sizeof(end), end.CommentLen);
    if (error != ERROR_SUCCESS)
        return error;

    LARGE_INTEGER actualSize{};
    if (!GetFileSizeEx(writer, &actualSize))
        return GetLastError();
    if (actualSize.QuadPart != static_cast<LONGLONG>(total))
        return ERROR_WRITE_FAULT;
    if (timeToNewest)
    {
        const FILETIME& time = CompareFileTime(&added.LastWrite, &inventory.Newest) > 0
            ? added.LastWrite : inventory.Newest;
        if (!SetFileTime(writer, nullptr, nullptr, &time))
            return GetLastError();
    }
    return operations->ProgressAddSize(0, TRUE) ? ERROR_SUCCESS : ERROR_CANCELLED;
}

namespace
{
class WideRawInflater
{
    CSalamanderZLIBAbstract* Library;
    CSalZLIB Stream{};
    bool Active = false;

public:
    explicit WideRawInflater(CSalamanderZLIBAbstract* library) : Library(library) {}
    ~WideRawInflater()
    {
        if (Active)
            Library->InflateEnd(&Stream);
    }
    WideRawInflater(const WideRawInflater&) = delete;
    WideRawInflater& operator=(const WideRawInflater&) = delete;

    DWORD Start()
    {
        if (!Library)
            return ERROR_NOT_SUPPORTED;
        const int result = Library->InflateInit2(&Stream, -15);
        Active = result == SAL_Z_OK;
        return Active ? ERROR_SUCCESS : result == SAL_Z_MEM_ERROR ? ERROR_NOT_ENOUGH_MEMORY : ERROR_INVALID_DATA;
    }

    ZipWide::InflateStep Step(unsigned char* input, std::uint32_t inputSize,
                              unsigned char* output, std::uint32_t outputSize)
    {
        using ZipWide::InflateResult;
        if (!Active)
            return {InflateResult::Invalid, 0, 0};
        Stream.next_in = input;
        Stream.avail_in = inputSize;
        Stream.next_out = output;
        Stream.avail_out = outputSize;
        const int result = Library->Inflate(&Stream, SAL_Z_NO_FLUSH);
        if (Stream.avail_in > inputSize || Stream.avail_out > outputSize)
            return {InflateResult::Invalid, 0, 0};
        const auto status = result == SAL_Z_STREAM_END ? InflateResult::End :
                            result == SAL_Z_OK ? InflateResult::More :
                            result == SAL_Z_MEM_ERROR ? InflateResult::NoMemory : InflateResult::Invalid;
        return {status, inputSize - Stream.avail_in, outputSize - Stream.avail_out};
    }

    DWORD Finish()
    {
        if (!Active)
            return ERROR_SUCCESS;
        Active = false;
        return Library->InflateEnd(&Stream) == SAL_Z_OK ? ERROR_SUCCESS : ERROR_INVALID_DATA;
    }
};

// Reuse the host's WinZip AES implementation. Context and derived keys
// are scrubbed even when the caller rejects provisional output or cancels.
class WideAesDecryptor
{
    CSalamanderCryptAbstract* Library;
    CSalAES Context{};
    bool Active = false;

public:
    explicit WideAesDecryptor(CSalamanderCryptAbstract* library) : Library(library) {}
    ~WideAesDecryptor()
    {
        if (Active)
        {
            BYTE discarded[10]{};
            Library->AESEnd(&Context, discarded, nullptr);
            SecureZeroMemory(discarded, sizeof(discarded));
        }
        SecureZeroMemory(&Context, sizeof(Context));
    }
    WideAesDecryptor(const WideAesDecryptor&) = delete;
    WideAesDecryptor& operator=(const WideAesDecryptor&) = delete;

    DWORD Open(unsigned strength, std::string_view password, BYTE* salt, const BYTE* expected)
    {
        if (!Library)
            return ERROR_NOT_SUPPORTED;
        if (password.size() > SAL_AES_MAX_PWD_LENGTH)
            return ERROR_INVALID_PASSWORD;
        WORD verifier = 0;
        const int result = Library->AESInit(&Context, static_cast<int>(strength),
            password.empty() ? "" : password.data(), password.size(), salt, &verifier);
        if (result != SAL_AES_ERR_GOOD_RETURN)
            return ERROR_INVALID_DATA;
        Active = true;
        const BYTE* actual = reinterpret_cast<const BYTE*>(&verifier);
        const bool same = (actual[0] ^ expected[0] | actual[1] ^ expected[1]) == 0;
        SecureZeroMemory(&verifier, sizeof(verifier));
        return same ? ERROR_SUCCESS : ERROR_INVALID_PASSWORD;
    }

    void Decode(BYTE* data, std::uint32_t size)
    {
        Library->AESDecrypt(&Context, data, size);
    }

    DWORD Finish(const BYTE (&expected)[10])
    {
        BYTE actual[10]{};
        DWORD length = sizeof(actual);
        Library->AESEnd(&Context, actual, &length);
        Active = false;
        unsigned different = 0;
        for (unsigned i = 0; i < sizeof(actual); ++i)
            different |= actual[i] ^ expected[i];
        SecureZeroMemory(actual, sizeof(actual));
        SecureZeroMemory(&Context, sizeof(Context));
        return length == sizeof(actual) && different == 0 ? ERROR_SUCCESS : ERROR_CRC;
    }
};

DWORD WideSinkError(HRESULT result)
{
    if (result == E_ABORT)
        return ERROR_CANCELLED;
    if (result == E_OUTOFMEMORY)
        return ERROR_NOT_ENOUGH_MEMORY;
    if (FAILED(result) && HRESULT_FACILITY(result) == FACILITY_WIN32 && HRESULT_CODE(result) != 0)
        return HRESULT_CODE(result);
    return ERROR_WRITE_FAULT;
}
} // namespace

// Internal only. The caller owns all provisional output and must discard the
// entire failed batch. No destination path, file handle, or overwrite logic
// is owned by this decoder. The SDK wrapper is responsible for error reporting.
DWORD CZipList::TransferWideFiles(CSalamanderForOperationsAbstract* operations, const WCHAR* path,
                                  const SalamanderSdk::UnicodeArchiveMemberV1* expected, DWORD count,
                                  const SalamanderSdk::UnicodeArchiveOutputV1* output, const std::string_view* password)
{
    if (!operations || !operations->ProgressGetHWND() || !SalamanderGeneral)
        return ERROR_INVALID_PARAMETER;
    return TransferWideFilesWithServices(path, expected, count, output, SalamanderGeneral->GetSalamanderZLIB(),
        [](void* context, int size) -> BOOL {
            return static_cast<CSalamanderForOperationsAbstract*>(context)->ProgressAddSize(size, TRUE);
        }, operations, password, SalamanderGeneral->GetSalamanderCrypt());
}

DWORD CZipList::TransferWideFilesWithServices(const WCHAR* path,
                                               const SalamanderSdk::UnicodeArchiveMemberV1* expected, DWORD count,
                                               const SalamanderSdk::UnicodeArchiveOutputV1* output,
                                               CSalamanderZLIBAbstract* library, WideProgress progress, void* progressContext,
                                               const std::string_view* password, CSalamanderCryptAbstract* cryptLibrary)
{
    if (!progress || !output || output->Size != sizeof(*output) || !output->WriteMember || !output->CompleteMember)
        return ERROR_INVALID_PARAMETER;
    std::vector<WideExtractionMember> selection;
    const DWORD prepared = PrepareWideExtraction(path, expected, count, selection, progress, progressContext);
    if (prepared != ERROR_SUCCESS)
        return prepared;

    // Same CRC implementation already linked into the ZIP module for W names.
    struct CrcTable
    {
        DWORD Values[256];
        CrcTable() { MakeCrcTable(Values); }
    };
    static const CrcTable crcTable;
    if (!library && std::any_of(selection.begin(), selection.end(), [](const auto& member) { return member.Method == 8; }))
        return ERROR_NOT_SUPPORTED;

    // Validate every selected encryption header before the first output
    // callback. The single check byte is not authentication; CRC and exact
    // byte counts remain mandatory after decoding. No secret is logged.
    if (password && password->size() > 4096)
        return ERROR_INVALID_PARAMETER;
    std::vector<std::unique_ptr<ZipWide::ZipCrypto>> decryptors(selection.size());
    std::vector<std::unique_ptr<WideAesDecryptor>> aesDecryptors(selection.size());
    for (std::size_t i = 0; i < selection.size(); ++i)
    {
        const auto& member = selection[i];
        if (!member.Encrypted)
            continue;
        if (!password)
            return ERROR_INVALID_PASSWORD;
        if (!progress(progressContext, 0))
            return ERROR_CANCELLED;
        if (member.AesVersion)
        {
            if (!cryptLibrary)
                return ERROR_NOT_SUPPORTED;
            const unsigned saltSize = SAL_AES_SALT_LENGTH(member.AesStrength);
            BYTE header[SAL_AES_MAX_SALT_LENGTH + SAL_AES_PWD_VER_LENGTH]{};
            ZipFile->FilePointer = member.DataOffset;
            if (Read(ZipFile, header, saltSize + SAL_AES_PWD_VER_LENGTH, NULL, NULL))
            {
                const DWORD error = GetLastError();
                return error ? error : ERROR_READ_FAULT;
            }
            auto aes = std::make_unique<WideAesDecryptor>(cryptLibrary);
            const DWORD error = aes->Open(member.AesStrength, *password, header, header + saltSize);
            if (error != ERROR_SUCCESS)
                return error;
            aesDecryptors[i] = std::move(aes);
            continue;
        }
        unsigned char encryptedHeader[ZipWide::ZipCrypto::HeaderSize];
        ZipFile->FilePointer = member.DataOffset;
        if (Read(ZipFile, encryptedHeader, sizeof(encryptedHeader), NULL, NULL))
        {
            const DWORD error = GetLastError();
            return error ? error : ERROR_READ_FAULT;
        }
        auto crypto = std::make_unique<ZipWide::ZipCrypto>();
        if (!crypto->Open(*password, encryptedHeader, member.PasswordCheck))
            return ERROR_INVALID_PASSWORD;
        decryptors[i] = std::move(crypto);
    }

    for (std::size_t i = 0; i < selection.size(); ++i)
    {
        const auto& member = selection[i];
        auto* crypto = decryptors[i].get();
        auto* aes = aesDecryptors[i].get();
        const QWORD leading = aes ? SAL_AES_SALT_LENGTH(member.AesStrength) + SAL_AES_PWD_VER_LENGTH :
                              crypto ? ZipWide::ZipCrypto::HeaderSize : 0;
        const QWORD trailing = aes ? SAL_AES_MAC_LENGTH(member.AesStrength) : 0;
        WideRawInflater inflater(library);
        if (member.Method == 8)
        {
            const DWORD result = inflater.Start();
            if (result != ERROR_SUCCESS)
                return result;
        }
        ZipFile->FilePointer = member.DataOffset + leading;
        DWORD ioError = ERROR_SUCCESS;
        const auto result = ZipWide::TransferPayload(member.Method, member.PackedSize - leading - trailing, member.UnpackedSize,
            member.Crc,
            [&](unsigned char* data, std::uint32_t size) {
                if (!Read(ZipFile, data, size, NULL, NULL))
                {
                    if (aes)
                        aes->Decode(data, size);
                    if (!crypto || crypto->Decode(data, size))
                        return true;
                    ioError = ERROR_INVALID_DATA;
                    return false;
                }
                ioError = GetLastError();
                if (ioError == ERROR_SUCCESS)
                    ioError = ERROR_READ_FAULT;
                return false;
            },
            [&](const unsigned char* data, std::uint32_t size) {
                const HRESULT accepted = output->WriteMember(output->Context, member.Index, data, size);
                if (accepted != S_OK)
                {
                    ioError = WideSinkError(accepted);
                    return false;
                }
                if (!progress(progressContext, static_cast<int>(size)))
                {
                    ioError = ERROR_CANCELLED;
                    return false;
                }
                return true;
            },
            [&]() { return progress(progressContext, 0) != FALSE; },
            [&](const unsigned char* data, std::uint32_t size, std::uint32_t crc) {
                return static_cast<std::uint32_t>(UpdateCrc(reinterpret_cast<const char*>(data), size, crc, crcTable.Values));
            },
            [&](unsigned char* data, std::uint32_t size, unsigned char* dest, std::uint32_t capacity) {
                return inflater.Step(data, size, dest, capacity);
            }, member.AesVersion != 2);

        using ZipWide::PayloadResult;
        switch (result)
        {
        case PayloadResult::Success: break;
        case PayloadResult::ReadFailed: return ioError ? ioError : ERROR_READ_FAULT;
        case PayloadResult::OutputFailed: return ioError ? ioError : ERROR_WRITE_FAULT;
        case PayloadResult::Cancelled: return ERROR_CANCELLED;
        case PayloadResult::CrcMismatch: return ERROR_CRC;
        case PayloadResult::NoMemory: return ERROR_NOT_ENOUGH_MEMORY;
        case PayloadResult::Unsupported: return ERROR_NOT_SUPPORTED;
        default: return ERROR_INVALID_DATA;
        }
        const DWORD finished = inflater.Finish();
        if (finished != ERROR_SUCCESS)
            return finished;
        if (aes)
        {
            BYTE mac[10]{};
            ZipFile->FilePointer = member.DataOffset + member.PackedSize - trailing;
            if (Read(ZipFile, mac, sizeof(mac), NULL, NULL))
            {
                const DWORD error = GetLastError();
                return error ? error : ERROR_READ_FAULT;
            }
            const DWORD authenticated = aes->Finish(mac);
            if (authenticated != ERROR_SUCCESS)
                return authenticated;
            if (!progress(progressContext, 0))
                return ERROR_CANCELLED;
        }
        const HRESULT complete = output->CompleteMember(output->Context, member.Index);
        if (complete != S_OK)
            return WideSinkError(complete);
        decryptors[i].reset();
        aesDecryptors[i].reset();
    }
    return ERROR_SUCCESS;
}

int CZipList::ListArchive(CSalamanderDirectoryAbstract* dir, BOOL& haveFiles)
{
    CALL_STACK_MESSAGE1("CZipList::ListArchive( )");
    int ret;

    haveFiles = FALSE;
    ret = CreateCFile(&ZipFile, ZipName, GENERIC_READ, FILE_SHARE_READ,
                      OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, PE_NOSKIP, NULL,
                      true, true); // set 'useReadCache' to TRUE -> optimized central directory reading
    if (ret)
        if (ret == ERR_LOWMEM)
            return ErrorID = IDS_LOWMEM;
        else
            return ErrorID = IDS_NODISPLAY;
    ErrorID = CheckZip();
    if (!ErrorID)
        return ErrorID = List(dir, haveFiles);
    return ErrorID;
}

int CZipList::List(CSalamanderDirectoryAbstract* dir, BOOL& haveFiles)
{
    CALL_STACK_MESSAGE1("CZipList::List()");
    CFileHeader* centralHeader;
    CFileInfo fileInfo;
    CFileData file;
    int errorID = 0;
    QWORD readOffset;
    //  char *              pathBuf;
    LPCTSTR path;
    LPTSTR name;

    if (ZeroZip)
        return 0;
    centralHeader = (CFileHeader*)malloc(MAX_HEADER_SIZE);
    fileInfo.Name = (LPTSTR)malloc(sizeof(TCHAR) * MAX_HEADER_SIZE);
    //  pathBuf = (char *) malloc( MAX_HEADER_SIZE);
    if (!centralHeader || !fileInfo.Name /* || !pathBuf*/)
    {
        if (centralHeader)
            free(centralHeader);
        //if (fileInfo.Name ) free(fileInfo.Name); freed in destructor
        //    if (pathBuf)
        //      free(pathBuf);
        return IDS_LOWMEM;
    }

START_LIST:
    // TRACE_I("zip listing started");

    haveFiles = FALSE;
    readOffset = CentrDirOffs + ExtraBytes;
    if (DiskNum != CentrDirStartDisk && MultiVol)
    {
        DiskNum = CentrDirStartDisk;
        errorID = ChangeDisk();
    }
    if (!errorID)
    {
        int sortByExtDirsAsFiles;
        int cnt = 0;

        SalamanderGeneral->GetConfigParameter(SALCFG_SORTBYEXTDIRSASFILES, &sortByExtDirsAsFiles,
                                              sizeof(sortByExtDirsAsFiles), NULL);

        QWORD readSize;
        for (readSize = 0; readSize < CentrDirSize; cnt++)
        {
            unsigned int s;
            int err = ReadCentralHeader(centralHeader, &readOffset, &s);
            if (err)
            {
                errorID = err;
                break;
            }
            readSize += s;
            if (centralHeader->Version >> 8 == HS_UNIX && !Unix)
            {
                Unix = TRUE;
                dir->Clear(NULL);
                dir->SetFlags(SALDIRFLAG_CASESENSITIVE);
                goto START_LIST;
            }
            int fileInfoNameLen = ProcessName(centralHeader, fileInfo.Name);
            if (fileInfoNameLen < 0)
            {
                errorID = IDS_ERRFORMAT;
                break;
            }
            ProcessHeader(centralHeader, &fileInfo);
            //      path = pathBuf;
            //      SplitPath(&path, &name, fileInfo.Name);
            // j.r. optimization instead of SplitPath
            path = fileInfo.Name;
            // _tcsrchr works correctly on MBCS file names
            name = _tcsrchr(fileInfo.Name, '\\');
            /*      name = fileInfo.Name + fileInfoNameLen;
      while (name > fileInfo.Name && *name != '\\')
        name--;*/
            if (name && (*name == '\\'))
            {
                *name = 0;
                name++;
            }
            else
            {
                name = fileInfo.Name;
                path = _T("");
            }
            int nameLen = (int)(fileInfo.Name + fileInfoNameLen - name);

            file.NameLen = nameLen;
            file.Name = (LPTSTR)SalamanderGeneral->Alloc(sizeof(TCHAR) * (file.NameLen + 1));
            if (!file.Name)
            {
                errorID = IDS_LOWMEM;
                break;
            }
            memcpy(file.Name, name, sizeof(TCHAR) * (file.NameLen + 1));
            //initialize remaining members of CFileData
            file.Size = CQuadWord().SetUI64(fileInfo.Size);
            file.Attr = fileInfo.FileAttr & FILE_ATTTRIBUTE_MASK;
            if (fileInfo.Flag & GPF_ENCRYPTED)
                file.Attr |= FILE_ATTRIBUTE_ENCRYPTED;
            file.LastWrite = fileInfo.LastWrite;
            file.DosName = NULL;
            file.Hidden = file.Attr & FILE_ATTRIBUTE_HIDDEN ? 1 : 0;
            file.PluginData = (DWORD_PTR) new CZIPFileData(fileInfo.CompSize, cnt, Unix);
            if (!file.PluginData)
            {
                SalamanderGeneral->Free(file.Name);
                errorID = IDS_LOWMEM;
                break;
            }

            if (!sortByExtDirsAsFiles && fileInfo.IsDir)
            {
                file.Ext = file.Name + file.NameLen; // directories do not have extensions
            }
            else
            {
                char* dot = file.Name + file.NameLen - 1;
                //search backward for last dot
                for (; dot >= file.Name && *dot != '.'; dot--)
                    ; // ".cvspass" is extension in Windows
                //dot found?
                if (dot >= file.Name)
                    file.Ext = dot + 1;
                else
                    file.Ext = file.Name + file.NameLen;
            }
            file.IsOffline = 0;
            if (fileInfo.IsDir)
            {
                file.IsLink = 0;
                if (!dir->AddDir(path, file, NULL))
                {
                    delete (CZIPFileData*)file.PluginData;
                    TRACE_E("Error adding directory " << path << "\\" << file.Name << " in the list");
                    SalamanderGeneral->Free(file.Name);
                    if (_tcslen(path) >= _MAX_PATH)
                    {
                        errorID = IDS_ERRADDDIR_TOOLONG;
                        // NOTE: no break! We continue parsing the archive
                    }
                    else
                    {
                        errorID = IDS_ERRADDDIR;
                        break;
                    }
                }
            }
            else
            {
                file.IsLink = SalamanderGeneral->IsFileLink(file.Ext);
                if (!dir->AddFile(path, file, NULL))
                {
                    delete (CZIPFileData*)file.PluginData;
                    TRACE_E("Error adding file " << path << "\\" << file.Name << " to the list");
                    SalamanderGeneral->Free(file.Name);
                    if (_tcslen(path) >= _MAX_PATH)
                    {
                        errorID = IDS_ERRADDFILE_TOOLONG;
                        // NOTE: no break! We continue parsing the archive
                    }
                    else
                    {
                        errorID = IDS_ERRADDFILE;
                        break;
                    }
                }
            }

            /*
      TRACE_I("Listing file: " << fileInfo.Name <<
              ", method: " << fileInfo.Method <<
              ", flag: " << fileInfo.Flag <<
              ", isdir: " << fileInfo.IsDir <<
              ", file attr: " << fileInfo.FileAttr);
*/
        }
        haveFiles = cnt > 0;
    }
    free(centralHeader);
    //free(fileInfo.Name); handled in the destructor
    //  free(pathBuf);

    // TRACE_I("zip listing finished");

    return errorID;
}

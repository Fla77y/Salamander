// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "win32_unicode_file_ops.h"
#include "win32_long_directory.h"
#include "win32_named_streams.h"

#include <shlobj.h>
#include <winioctl.h>
#include <algorithm>
#include <cstring>
#include <string_view>
#include <vector>

namespace Salamander
{
inline bool TryEncodeUnicodeFileDrop(const std::vector<Utf16DiskPath>& files,
                                    std::vector<unsigned char>& bytes)
{
    bytes.clear();
    if (files.empty() || files.size() > 1024)
        return false;
    std::size_t units = 1;
    for (const auto& file : files)
    {
        if (file.Value().empty())
            return false;
        units += file.Value().size() + 1;
    }
    const std::size_t size = sizeof(DROPFILES) + units * sizeof(char16_t);
    if (size > 8 * 1024 * 1024)
        return false;
    DROPFILES header{};
    header.pFiles = sizeof(header);
    header.fWide = TRUE;
    bytes.resize(size);
    memcpy(bytes.data(), &header, sizeof(header));
    std::size_t offset = sizeof(header);
    for (const auto& file : files)
    {
        const std::size_t length = (file.Value().size() + 1) * sizeof(char16_t);
        memcpy(bytes.data() + offset, file.Value().c_str(), length);
        offset += length;
    }
    return true;
}

inline DWORD UnicodeClipboardTransferEffect(DWORD advertisedEffect)
{
    const DWORD transfer = advertisedEffect & (DROPEFFECT_COPY | DROPEFFECT_MOVE);
    return transfer == DROPEFFECT_COPY || transfer == DROPEFFECT_MOVE ? transfer : DROPEFFECT_NONE;
}

// Parse the HGLOBAL snapshot returned by IDataObject. Never pass a malformed
// list, an ANSI alias or an unvalidated device path to a filesystem API.
inline bool TryReadUnicodeClipboardFiles(const void* data, std::size_t bytes,
                                         std::vector<Utf16DiskPath>& files, DWORD& error)
{
    files.clear();
    error = ERROR_INVALID_DATA;
    DROPFILES header{};
    if (!data || bytes < sizeof(header) || bytes > 8 * 1024 * 1024)
        return false;
    memcpy(&header, data, sizeof(header));
    if (!header.fWide || header.pFiles < sizeof(header) || header.pFiles >= bytes ||
        header.pFiles % alignof(wchar_t) != 0)
        return false;

    const auto* text = reinterpret_cast<const wchar_t*>(
        static_cast<const unsigned char*>(data) + header.pFiles);
    const auto capacity = (bytes - header.pFiles) / sizeof(wchar_t);
    std::vector<Utf16DiskPath> snapshot;
    for (std::size_t start = 0; start < capacity;)
    {
        if (text[start] == L'\0')
        {
            if (snapshot.empty())
                return false;
            files.swap(snapshot);
            error = ERROR_SUCCESS;
            return true;
        }
        std::size_t end = start;
        while (end < capacity && text[end] != L'\0' && end - start < 32767)
            ++end;
        if (end == capacity || end - start == 32767 || snapshot.size() == 1024)
            return false;

        std::wstring_view path(text + start, end - start);
        std::u16string absolute;
        if (path.size() >= 8 && CompareStringOrdinal(path.data(), 8, L"\\\\?\\UNC\\", 8, TRUE) == CSTR_EQUAL)
        {
            absolute = u"\\\\";
            path.remove_prefix(8);
        }
        else if (path.size() >= 4 && path.substr(0, 4) == L"\\\\?\\")
        {
            path.remove_prefix(4);
            if (path.size() < 3 || path[1] != L':' || path[2] != L'\\')
                return false;
        }
        absolute.append(path.begin(), path.end());
        Utf16DiskPath file;
        Utf16PathError pathError;
        if (!Utf16DiskPath::TryCreateAbsolute(absolute, file, pathError))
        {
            error = ERROR_INVALID_NAME;
            return false;
        }
        snapshot.push_back(std::move(file));
        start = end + 1;
    }
    return false; // Missing final list terminator.
}

// Keep the validated file open until the transfer completes. A copy also
// prevents writes while its size and identity are used by the copy engine.
inline HANDLE OpenUnicodeClipboardSource(const std::wstring& path, DWORD effect,
                                         BY_HANDLE_FILE_INFORMATION& info, DWORD& error,
                                         bool allowDelete = false, bool allowDirectories = false)
{
    const bool moving = effect == DROPEFFECT_MOVE;
    HANDLE source = CreateFileW(path.c_str(), moving ? DELETE | FILE_READ_ATTRIBUTES : GENERIC_READ,
        moving ? FILE_SHARE_READ | FILE_SHARE_WRITE : FILE_SHARE_READ | (allowDelete ? FILE_SHARE_DELETE : 0),
        nullptr, OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (source == INVALID_HANDLE_VALUE)
    {
        error = GetLastError();
        return source;
    }

    if (!GetFileInformationByHandle(source, &info))
        error = GetLastError();
    else if ((info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) ||
             (!moving && !allowDirectories && (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)))
        error = ERROR_NOT_SUPPORTED;
    else if (!moving && !info.nFileIndexHigh && !info.nFileIndexLow)
        error = ERROR_FILE_INVALID;
    else
    {
        error = ERROR_SUCCESS;
        return source;
    }
    CloseHandle(source);
    return INVALID_HANDLE_VALUE;
}

// The caller holds a read handle that allows deletion but denies writes.
// Retain the published destination through the same verified completion used
// by the background F6 worker. A failed verification preserves the source;
// never remove a published destination on that failure.
inline bool MoveUnicodeClipboardFileByCopy(const Utf16DiskPath& source,
                                           const Utf16DiskPath& destination,
                                           const BY_HANDLE_FILE_INFORMATION& expected, DWORD& error)
{
    HANDLE copiedFile = INVALID_HANDLE_VALUE;
    if (!TryCopyUnicodeFileNoOverwrite(source, destination, error, &expected, &copiedFile))
        return false;

    struct CopyGuard { HANDLE file; ~CopyGuard() { CloseHandle(file); } } copy{copiedFile};
    BY_HANDLE_FILE_INFORMATION copiedIdentity{};
    if (!GetFileInformationByHandle(copiedFile, &copiedIdentity))
    {
        error = GetLastError();
        return false;
    }
    return TryCompleteUnicodeMoveAfterCopy(source, destination, expected,
        copiedIdentity, error, nullptr, nullptr, false, copiedFile);
}

inline bool RenameUnicodeClipboardSource(HANDLE source, const Utf16DiskPath& destination, DWORD& error)
{
    std::wstring target;
    return UnicodeFileOperationsDetail::TryGetExtendedPath(destination, target, error) &&
        UnicodeFileOperationsDetail::TryRenameOpenFileNoOverwrite(source, target, error);
}

inline std::wstring UnicodeClipboardVolumeName(HANDLE file)
{
    // Native device names distinguish cloned volume serials and remain
    // available on Windows volumes that have no registered GUID path.
    const DWORD options = VOLUME_NAME_NT | FILE_NAME_OPENED;
    const DWORD capacity = GetFinalPathNameByHandleW(file, nullptr, 0, options);
    if (!capacity || capacity > 32767)
        return {};
    std::wstring path(capacity, L'\0');
    const DWORD length = GetFinalPathNameByHandleW(file, path.data(), capacity, options);
    if (!length || length >= capacity)
        return {};
    path.resize(length);
    constexpr wchar_t prefix[] = L"\\Device\\";
    if (path.compare(0, _countof(prefix) - 1, prefix) != 0)
        return {};
    const auto end = path.find(L'\\', _countof(prefix) - 1);
    if (end == std::wstring::npos)
        return {};
    path.resize(end);
    if (path.rfind(L"\\Device\\HarddiskVolume", 0) != 0 && path.rfind(L"\\Device\\Volume{", 0) != 0)
        return {};
    return path;
}

// Legacy BuildScriptMain clears the read-only attribute only for CD-ROM
// drives or remote CDFS sources, and only if the global option is enabled.
inline bool ShouldClearUnicodeCopyReadOnly(bool enabled, UINT driveType, const wchar_t* fileSystem) noexcept
{
    return enabled && (driveType == DRIVE_CDROM ||
        (driveType == DRIVE_REMOTE && fileSystem &&
         CompareStringOrdinal(fileSystem, -1, L"CDFS", -1, TRUE) == CSTR_EQUAL));
}

// Resolve this policy against the selected source's retained handle. UNC
// paths are remote, as in BuildScriptMain; mapped drive letters use Win32.
inline bool ResolveUnicodeCopyReadOnly(bool enabled, const Utf16DiskPath& source, HANDLE sourceHandle)
{
    if (!enabled)
        return false;
    const auto& path = source.Value();
    UINT driveType = DRIVE_REMOTE;
    if (path.size() >= 3 && path[1] == u':')
    {
        const wchar_t root[]{static_cast<wchar_t>(path[0]), L':', L'\\', L'\0'};
        driveType = GetDriveTypeW(root);
    }
    wchar_t fileSystem[MAX_PATH]{};
    if (driveType == DRIVE_REMOTE &&
        !GetVolumeInformationByHandleW(sourceHandle, nullptr, 0, nullptr, nullptr, nullptr,
                                        fileSystem, MAX_PATH))
        return false; // same conservative default as the original volume query
    return ShouldClearUnicodeCopyReadOnly(enabled, driveType, fileSystem);
}

// Bind the target directory itself, not just its name. FILE_LIST_DIRECTORY
// is a real read access for sharing purposes; omitting FILE_SHARE_DELETE
// denies ordinary renames of this open directory while the copy is running.
inline HANDLE OpenUnicodeTreeTargetParent(const Utf16DiskPath& parent,
                                         BY_HANDLE_FILE_INFORMATION& identity, DWORD& error)
{
    identity = {};
    std::wstring path;
    if (!UnicodeFileOperationsDetail::TryGetExtendedPath(parent, path, error))
        return INVALID_HANDLE_VALUE;
    const HANDLE handle = CreateFileW(path.c_str(), FILE_LIST_DIRECTORY | FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
    {
        error = GetLastError();
        return handle;
    }
    if (!GetFileInformationByHandle(handle, &identity))
        error = GetLastError();
    else if ((identity.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) !=
             FILE_ATTRIBUTE_DIRECTORY || (!identity.nFileIndexHigh && !identity.nFileIndexLow))
        error = ERROR_FILE_INVALID;
    else
    {
        error = ERROR_SUCCESS;
        return handle;
    }
    CloseHandle(handle);
    return INVALID_HANDLE_VALUE;
}

inline bool SameUnicodeTreeDirectory(const BY_HANDLE_FILE_INFORMATION& expected,
                                     const BY_HANDLE_FILE_INFORMATION& actual) noexcept
{
    return (expected.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ==
               FILE_ATTRIBUTE_DIRECTORY &&
        (actual.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ==
               FILE_ATTRIBUTE_DIRECTORY &&
        (actual.nFileIndexHigh || actual.nFileIndexLow) &&
        expected.dwVolumeSerialNumber == actual.dwVolumeSerialNumber &&
        expected.nFileIndexHigh == actual.nFileIndexHigh &&
        expected.nFileIndexLow == actual.nFileIndexLow;
}

// Match the legacy directory creation policy before children are created.
// Compression is a filesystem-managed attribute, not a FileBasicInfo flag.
inline bool SetVerifiedTreeDirectoryCompression(HANDLE directory, bool compressed, DWORD& error)
{
    BY_HANDLE_FILE_INFORMATION before{}, after{};
    if (!GetFileInformationByHandle(directory, &before))
    {
        error = GetLastError();
        return false;
    }
    if ((before.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) !=
        FILE_ATTRIBUTE_DIRECTORY || (!before.nFileIndexHigh && !before.nFileIndexLow))
    {
        error = ERROR_FILE_INVALID;
        return false;
    }
    if (((before.dwFileAttributes & FILE_ATTRIBUTE_COMPRESSED) != 0) != compressed)
    {
        USHORT format = compressed ? COMPRESSION_FORMAT_DEFAULT : COMPRESSION_FORMAT_NONE;
        DWORD returned = 0;
        if (!DeviceIoControl(directory, FSCTL_SET_COMPRESSION, &format, sizeof(format),
                             nullptr, 0, &returned, nullptr) ||
            !GetFileInformationByHandle(directory, &after))
        {
            error = GetLastError();
            return false;
        }
        if (!SameUnicodeTreeDirectory(before, after) ||
            ((after.dwFileAttributes & FILE_ATTRIBUTE_COMPRESSED) != 0) != compressed)
        {
            error = ERROR_INVALID_DATA;
            return false;
        }
    }
    error = ERROR_SUCCESS;
    return true;
}

// Optional F5 policy. Clipboard transfers retain the original unfiltered
// behavior. Filter regular files, never the directory names themselves.
struct UnicodeTreeCopyPolicy
{
    void* context = nullptr;
    bool (*matchesFile)(void*, std::wstring_view, const WIN32_FILE_ATTRIBUTE_DATA&) = nullptr;
    bool skipEmptyDirectories = false;
    bool preserveDirectoryTime = false; // original Preserve Dir Time: last-write only
    bool copyBasicDirectoryAttributes = false; // ordinary legacy directory flags
    bool clearReadOnly = false; // resolved optical-media policy, never a global clear
    bool ignoreAlternateStreams = false; // saved Ignore ADS
    bool preserveNamedStreams = false; // F5: file and directory ADS when not ignored
    bool copyBasicFileAttributes = false; // ordinary F5 file flags
    bool preserveFileArchive = false; // CopyAttrs: otherwise set the archive bit
    bool preserveDirectoryCompression = false; // CopyAttrs: apply before creating descendants
    bool copyFileCompression = false; // F5: legacy destination inheritance or CopyAttrs
    bool preserveFileCompression = false;
    bool copySecurity = false; // original owner/group/DACL option
};

inline bool CopyUnicodeClipboardTree(const Utf16DiskPath& source, const Utf16DiskPath& parent,
                                     const Utf16DiskPath& destination, ULONGLONG& remainingBytes,
                                     DWORD& error, const UnicodeTreeCopyPolicy* policy = nullptr,
                                     const BY_HANDLE_FILE_INFORMATION* expectedRoot = nullptr,
                                     bool* publishedTree = nullptr,
                                     const BY_HANDLE_FILE_INFORMATION* expectedTargetParent = nullptr)
{
    if (publishedTree)
        *publishedTree = false;
    struct ParentGuard
    {
        HANDLE handle = INVALID_HANDLE_VALUE;
        ~ParentGuard() { if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle); }
    } targetGuard;
    BY_HANDLE_FILE_INFORMATION targetIdentity{};
    // Preserve the existing unfiltered clipboard path. F5 binds the target
    // before inspecting sources or spending the byte budget.
    if (policy || expectedTargetParent)
    {
        targetGuard.handle = OpenUnicodeTreeTargetParent(parent, targetIdentity, error);
        if (targetGuard.handle == INVALID_HANDLE_VALUE)
            return false;
        if (expectedTargetParent && !SameUnicodeTreeDirectory(*expectedTargetParent, targetIdentity))
        {
            error = ERROR_FILE_INVALID;
            return false;
        }
    }
    const auto verifyTarget = [&]()
    {
        if (targetGuard.handle == INVALID_HANDLE_VALUE)
            return true;
        BY_HANDLE_FILE_INFORMATION current{};
        const HANDLE handle = OpenUnicodeTreeTargetParent(parent, current, error);
        if (handle == INVALID_HANDLE_VALUE)
            return false;
        CloseHandle(handle);
        if (!SameUnicodeTreeDirectory(targetIdentity, current))
        {
            error = ERROR_FILE_INVALID;
            return false;
        }
        return true;
    };
    struct Entry
    {
        std::size_t parent = 0;
        Utf16FileName name;
        Utf16DiskPath path;
        std::wstring leaf;
        BY_HANDLE_FILE_INFORMATION info{};
        NamedStreamsDetail::Inventory streams;
        bool included = true;
    };
    struct LockedEntries
    {
        std::vector<HANDLE> handles;
        ~LockedEntries() { for (HANDLE handle : handles) CloseHandle(handle); }
    } locked;
    constexpr std::size_t maxEntries = 1024;
    locked.handles.reserve(maxEntries);
    std::vector<Entry> tree(1);
    tree.front().path = source;
    std::size_t examined = 1;
    const bool skipEmpty = policy && policy->skipEmptyDirectories;
    const bool preserveTime = policy && policy->preserveDirectoryTime;
    const bool copyBasicAttributes = policy && policy->copyBasicDirectoryAttributes;
    const bool preserveStreams = policy && policy->preserveNamedStreams && !policy->ignoreAlternateStreams;
    const bool preserveCompression = policy && policy->preserveDirectoryCompression;
    const bool copyFileCompression = policy && policy->copyFileCompression;
    const bool preserveFileCompression = copyFileCompression && policy->preserveFileCompression;
    const bool copySecurity = policy && policy->copySecurity;
    const bool retainDirectories = preserveTime || copyBasicAttributes || preserveStreams || preserveCompression || copyFileCompression || copySecurity;
    const auto matches = [&](std::wstring_view name, const WIN32_FILE_ATTRIBUTE_DATA& attributes)
    {
        return !policy || !policy->matchesFile ||
            policy->matchesFile(policy->context, name, attributes);
    };
    for (std::size_t index = 0; index < tree.size(); ++index)
    {
        auto& entry = tree[index];
        std::wstring extended;
        if (!UnicodeFileOperationsDetail::TryGetExtendedPath(entry.path, extended, error))
            return false;
        const HANDLE handle = OpenUnicodeClipboardSource(extended, DROPEFFECT_COPY, entry.info, error, false, true);
        if (handle == INVALID_HANDLE_VALUE)
            return false;
        locked.handles.push_back(handle);
        if (index == 0 &&
            (!(entry.info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
             (expectedRoot &&
              (expectedRoot->dwVolumeSerialNumber != entry.info.dwVolumeSerialNumber ||
               expectedRoot->nFileIndexHigh != entry.info.nFileIndexHigh ||
               expectedRoot->nFileIndexLow != entry.info.nFileIndexLow))))
        {
            error = ERROR_FILE_INVALID;
            return false;
        }
        if (!(entry.info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        {
            // Re-evaluate the predicate against the locked source identity,
            // not a potentially stale FindFirstFile snapshot.
            WIN32_FILE_ATTRIBUTE_DATA attributes{};
            attributes.dwFileAttributes = entry.info.dwFileAttributes;
            attributes.ftCreationTime = entry.info.ftCreationTime;
            attributes.ftLastAccessTime = entry.info.ftLastAccessTime;
            attributes.ftLastWriteTime = entry.info.ftLastWriteTime;
            attributes.nFileSizeHigh = entry.info.nFileSizeHigh;
            attributes.nFileSizeLow = entry.info.nFileSizeLow;
            if (!matches(entry.leaf, attributes))
            {
                entry.included = false;
                continue;
            }
            const ULONGLONG size = (static_cast<ULONGLONG>(entry.info.nFileSizeHigh) << 32) | entry.info.nFileSizeLow;
            if (size > remainingBytes)
            {
                error = ERROR_FILE_TOO_LARGE;
                return false;
            }
            remainingBytes -= size;
            continue;
        }

        entry.included = !skipEmpty;
        const auto& value = entry.path.Value();
        const std::wstring name(value.begin(), value.end());
        std::vector<LongDirectoryEntry> children;
        if (!TryEnumerateLongDirectory(name.c_str(), children, error, maxEntries - examined))
            return false;
        examined += children.size();
        for (const auto& child : children)
        {
            if (!(child.attributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                // Excluded entries need not be opened, e.g. a locked file
                // which the user explicitly excluded with a name mask.
                WIN32_FILE_ATTRIBUTE_DATA attributes{};
                attributes.dwFileAttributes = child.attributes;
                attributes.ftLastWriteTime = child.lastWrite;
                attributes.nFileSizeHigh = static_cast<DWORD>(child.size >> 32);
                attributes.nFileSizeLow = static_cast<DWORD>(child.size);
                if (!matches(child.name, attributes))
                    continue;
            }
            Entry item;
            item.parent = index;
            item.leaf = child.name;
            Utf16PathError pathError;
            if (!Utf16FileName::TryCreate(std::u16string(child.name.begin(), child.name.end()), item.name, pathError) ||
                !tree[index].path.TryAppend(item.name, item.path, pathError))
            {
                error = pathError == Utf16PathError::PathTooLong ? ERROR_FILENAME_EXCED_RANGE : ERROR_INVALID_NAME;
                return false;
            }
            tree.push_back(std::move(item));
        }
    }

    // Parents precede children in the plan. Propagate inclusion backwards
    // so SkipEmptyDirs also removes directories emptied by the file filter.
    if (skipEmpty)
    {
        for (std::size_t index = tree.size(); index > 1; --index)
            if (tree[index - 1].included)
                tree[tree[index - 1].parent].included = true;
        if (!tree.front().included)
        {
            error = ERROR_SUCCESS;
            return true; // successful no-op, no staging directory created
        }
    }

    // A different spelling (junction in an ancestor, short name, mapped
    // path) can identify a directory inside the source. The textual prefix
    // check below cannot detect that. Compare the pinned destination parent
    // with every scanned source directory, including filtered-out directories,
    // before allocating a staging subtree. Keep the fully filtered no-op.
    if (targetGuard.handle != INVALID_HANDLE_VALUE &&
        std::any_of(tree.begin(), tree.end(), [&](const Entry& entry)
        {
            return SameUnicodeTreeDirectory(entry.info, targetIdentity);
        }))
    {
        error = ERROR_INVALID_PARAMETER;
        return false;
    }

    // Capture requested security before any staging allocation. A UI caller
    // may explicitly disable Copy Security after confirming a non-ACL target;
    // a direct caller must not silently lose requested security.
    std::vector<UnicodeFileOperationsDetail::CopySecuritySnapshot> security(copySecurity ? tree.size() : 0);
    if (copySecurity)
    {
        DWORD flags = 0;
        if (!GetVolumeInformationByHandleW(targetGuard.handle, nullptr, 0, nullptr, nullptr,
                                           &flags, nullptr, 0))
        {
            error = GetLastError();
            return false;
        }
        if (!(flags & FILE_PERSISTENT_ACLS))
        {
            error = ERROR_NOT_SUPPORTED;
            return false;
        }
        for (std::size_t index = 0; index < tree.size(); ++index)
        {
            if (!tree[index].included)
                continue;
            error = security[index].Read(locked.handles[index]);
            if (error != ERROR_SUCCESS)
                return false;
        }
    }
    const auto applySecurity = [&](std::size_t index, HANDLE target)
    {
        if (!copySecurity)
            return true;
        error = security[index].Verify(locked.handles[index]);
        if (error == ERROR_SUCCESS)
            error = security[index].Apply(target);
        return error == ERROR_SUCCESS;
    };

    // Account only for included entries after pruning. Keep both stream
    // metadata and aggregate named-stream count bounded before any staging.
    const auto queryStreams = [&](HANDLE file, NamedStreamsDetail::Inventory& inventory)
    {
        DWORD flags = 0;
        if (!GetVolumeInformationByHandleW(file, nullptr, 0, nullptr, nullptr, &flags, nullptr, 0))
        {
            error = GetLastError();
            return false;
        }
        if (!(flags & FILE_NAMED_STREAMS))
            return true;
        error = NamedStreamsDetail::Query(file, inventory);
        return error == ERROR_SUCCESS;
    };
    if (preserveStreams)
    {
        std::size_t streamCount = 0;
        for (std::size_t index = 0; index < tree.size(); ++index)
        {
            auto& entry = tree[index];
            if (!entry.included)
                continue;
            if (!queryStreams(locked.handles[index], entry.streams))
                return false;
            if (entry.streams.size() > maxEntries - streamCount)
            {
                error = ERROR_BUFFER_OVERFLOW;
                return false;
            }
            streamCount += entry.streams.size();
            for (const auto& stream : entry.streams)
            {
                const auto bytes = static_cast<ULONGLONG>(stream.second);
                if (bytes > remainingBytes)
                {
                    error = ERROR_FILE_TOO_LARGE;
                    return false;
                }
                remainingBytes -= bytes;
            }
        }
        if (streamCount != 0)
        {
            std::wstring parentPath;
            if (!UnicodeFileOperationsDetail::TryGetExtendedPath(parent, parentPath, error))
                return false;
            const HANDLE targetParent = CreateFileW(parentPath.c_str(), FILE_READ_ATTRIBUTES,
                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
            if (targetParent == INVALID_HANDLE_VALUE)
            {
                error = GetLastError();
                return false;
            }
            DWORD flags = 0;
            const BOOL queried = GetVolumeInformationByHandleW(targetParent, nullptr, 0, nullptr,
                nullptr, &flags, nullptr, 0);
            error = queried ? ERROR_SUCCESS : GetLastError();
            CloseHandle(targetParent);
            if (!queried)
                return false;
            if (!(flags & FILE_NAMED_STREAMS))
            {
                error = ERROR_NOT_SUPPORTED; // never silently discard requested ADS
                return false;
            }
        }
    }

    const auto checkStreams = [&](std::size_t index, HANDLE target)
    {
        NamedStreamsDetail::Inventory sourceNow, targetNow;
        if (!queryStreams(locked.handles[index], sourceNow) || !queryStreams(target, targetNow))
            return false;
        if (sourceNow != tree[index].streams || targetNow != tree[index].streams)
        {
            error = ERROR_INVALID_DATA;
            return false;
        }
        return true;
    };
    const auto copyDirectoryStreams = [&](std::size_t index, HANDLE directory)
    {
        if (!preserveStreams)
            return true;
        const auto& expected = tree[index].streams;
        if (expected.empty())
            return checkStreams(index, directory);
        NamedStreamsDetail::Inventory before;
        if (!queryStreams(directory, before))
            return false;
        if (!before.empty())
        {
            error = ERROR_ALREADY_EXISTS;
            return false;
        }
        // Only BACKUP_ALTERNATE_DATA is restored to the verified new
        // directory. Do not copy security, links or other backup records.
        error = NamedStreamsDetail::Copy(locked.handles[index], directory, expected);
        return error == ERROR_SUCCESS && checkStreams(index, directory);
    };

    // A known unsupported target cannot preserve a compressed included
    // file or directory. Reject before allocating any staging subtree.
    if ((preserveCompression || preserveFileCompression) &&
        std::any_of(tree.begin(), tree.end(), [&](const Entry& entry)
        {
            return entry.included && (entry.info.dwFileAttributes & FILE_ATTRIBUTE_COMPRESSED) &&
                ((entry.info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ?
                    preserveCompression : preserveFileCompression);
        }))
    {
        DWORD flags = 0;
        if (!GetVolumeInformationByHandleW(targetGuard.handle, nullptr, 0, nullptr, nullptr,
                                           &flags, nullptr, 0))
        {
            error = GetLastError();
            return false;
        }
        if (!(flags & FILE_FILE_COMPRESSION))
        {
            error = ERROR_NOT_SUPPORTED;
            return false;
        }
    }

    static std::atomic<unsigned long long> nextStage{0};
    wchar_t stageName[64];
    swprintf_s(stageName, L".opensal-tree-%08lX-%016llX-%016llX", GetCurrentProcessId(),
               static_cast<unsigned long long>(GetTickCount64()), ++nextStage);
    Utf16FileName stageComponent;
    Utf16PathError pathError;
    std::vector<Utf16DiskPath> staged(tree.size());
    if (!Utf16FileName::TryCreate(std::u16string(stageName, stageName + wcslen(stageName)), stageComponent, pathError) ||
        !parent.TryAppend(stageComponent, staged.front(), pathError))
    {
        error = ERROR_FILENAME_EXCED_RANGE;
        return false;
    }
    std::wstring stagePath, finalPath;
    if (!UnicodeFileOperationsDetail::TryGetExtendedPath(staged.front(), stagePath, error) ||
        !UnicodeFileOperationsDetail::TryGetExtendedPath(destination, finalPath, error))
        return false;
    for (std::size_t index = 1; index < tree.size(); ++index)
    {
        if (!tree[index].included)
            continue;
        if (!staged[tree[index].parent].TryAppend(tree[index].name, staged[index], pathError))
        {
            error = ERROR_FILENAME_EXCED_RANGE;
            return false;
        }
    }
    const auto& original = source.Value();
    const auto& target = destination.Value();
    const std::wstring originalName(original.begin(), original.end());
    const std::wstring targetName(target.begin(), target.end());
    if (target.size() > original.size() && target[original.size()] == u'\\' &&
        CompareStringOrdinal(targetName.c_str(), static_cast<int>(original.size()),
                             originalName.c_str(), static_cast<int>(original.size()), TRUE) == CSTR_EQUAL)
    {
        error = ERROR_INVALID_PARAMETER;
        return false;
    }
    // A target already occupied before staging needs no temporary subtree.
    // Preserve the final atomic no-replace rename for later collisions.
    if (!verifyTarget())
        return false;
    if (targetGuard.handle != INVALID_HANDLE_VALUE)
    {
        if (GetFileAttributesW(finalPath.c_str()) != INVALID_FILE_ATTRIBUTES)
        {
            error = ERROR_ALREADY_EXISTS;
            return false;
        }
        error = GetLastError();
        if (error != ERROR_FILE_NOT_FOUND)
            return false;
    }
    // Retain child directory handles for postorder metadata operations.
    // Allocate before creating staging entries; do not reopen children by
    // name after copying their descendants.
    struct DirectoryHandles
    {
        std::vector<HANDLE> values;
        void Close() noexcept
        {
            for (auto& handle : values)
                if (handle != INVALID_HANDLE_VALUE)
                {
                    CloseHandle(handle);
                    handle = INVALID_HANDLE_VALUE;
                }
        }
        ~DirectoryHandles() { Close(); }
    } directories;
    if (retainDirectories)
        directories.values.resize(tree.size(), INVALID_HANDLE_VALUE);

    if (!CreateDirectoryW(stagePath.c_str(), nullptr))
    {
        error = GetLastError();
        return false;
    }
    const HANDLE stage = UnicodeFileOperationsDetail::OpenCopyTargetWithSecurity(
        stagePath.c_str(), FILE_READ_ATTRIBUTES |
        (tree.front().streams.empty() ? 0 : GENERIC_WRITE) |
        (preserveCompression ? GENERIC_READ | GENERIC_WRITE : 0) |
        (copySecurity ? DELETE | FILE_WRITE_ATTRIBUTES : 0), FILE_SHARE_READ | FILE_SHARE_WRITE,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, copySecurity);
    if (stage == INVALID_HANDLE_VALUE)
    {
        error = GetLastError();
        return false;
    }
    struct StageGuard
    {
        HANDLE handle;
        ~StageGuard() { if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle); }
    } stageGuard{stage};
    BY_HANDLE_FILE_INFORMATION stageInfo{};
    if (!GetFileInformationByHandle(stage, &stageInfo) ||
        (stageInfo.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != FILE_ATTRIBUTE_DIRECTORY)
    {
        error = ERROR_DIRECTORY;
        return false;
    }
    if (preserveCompression && !SetVerifiedTreeDirectoryCompression(
            stage, (tree.front().info.dwFileAttributes & FILE_ATTRIBUTE_COMPRESSED) != 0, error))
        return false;
    if (preserveStreams)
    {
        if (!stageInfo.nFileIndexHigh && !stageInfo.nFileIndexLow)
        {
            error = ERROR_FILE_INVALID;
            return false;
        }
        if (!copyDirectoryStreams(0, stage))
            return false;
    }
    // Match DoCreateDir: apply security before descendants acquire inherited ACEs.
    if (!applySecurity(0, stage))
        return false;
    for (std::size_t index = 1; index < tree.size(); ++index)
    {
        const auto& entry = tree[index];
        if (!entry.included)
            continue;
        if (entry.info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        {
            std::wstring path;
            if (!UnicodeFileOperationsDetail::TryGetExtendedPath(staged[index], path, error))
                return false;
            if (!CreateDirectoryW(path.c_str(), nullptr))
            {
                error = GetLastError();
                return false;
            }
            if (retainDirectories)
            {
                auto& directory = directories.values[index];
                directory = UnicodeFileOperationsDetail::OpenCopyTargetWithSecurity(
                    path.c_str(), FILE_READ_ATTRIBUTES | FILE_WRITE_ATTRIBUTES |
                    (entry.streams.empty() ? 0 : GENERIC_WRITE) |
                    (preserveCompression ? GENERIC_READ | GENERIC_WRITE : 0),
                    FILE_SHARE_READ | FILE_SHARE_WRITE,
                    FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, copySecurity);
                if (directory == INVALID_HANDLE_VALUE)
                {
                    error = GetLastError();
                    return false;
                }
                BY_HANDLE_FILE_INFORMATION info{};
                if (!GetFileInformationByHandle(directory, &info))
                {
                    error = GetLastError();
                    return false;
                }
                if ((info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) !=
                        FILE_ATTRIBUTE_DIRECTORY || (!info.nFileIndexHigh && !info.nFileIndexLow))
                {
                    error = ERROR_FILE_INVALID;
                    return false;
                }
                if (preserveCompression && !SetVerifiedTreeDirectoryCompression(
                        directory, (entry.info.dwFileAttributes & FILE_ATTRIBUTE_COMPRESSED) != 0, error))
                    return false;
                if (!copyDirectoryStreams(index, directory) || !applySecurity(index, directory))
                    return false;
            }
        }
        else
        {
            // Inspect the actual retained file after the existing CopyFileEx
            // path, before publishing the root.
            HANDLE copied = INVALID_HANDLE_VALUE, compressionGuard = INVALID_HANDLE_VALUE;
            struct CopyGuard
            {
                HANDLE& handle;
                HANDLE& additional;
                void Close()
                {
                    if (additional != INVALID_HANDLE_VALUE) CloseHandle(additional);
                    if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle);
                    additional = handle = INVALID_HANDLE_VALUE;
                }
                ~CopyGuard() { Close(); }
            } copyGuard{copied, compressionGuard};
            UnicodeFileOperationsDetail::CopyCompressionPolicy compression{
                (entry.info.dwFileAttributes & FILE_ATTRIBUTE_COMPRESSED) != 0, &compressionGuard};
            if (copyFileCompression && !preserveFileCompression)
            {
                // With CopyAttrs off the worker creates a file with the
                // compression state of its actual destination directory.
                const HANDLE directory = entry.parent == 0 ? stage : directories.values[entry.parent];
                BY_HANDLE_FILE_INFORMATION parentInfo{};
                if (!GetFileInformationByHandle(directory, &parentInfo))
                {
                    error = GetLastError();
                    return false;
                }
                compression.compressed = (parentInfo.dwFileAttributes & FILE_ATTRIBUTE_COMPRESSED) != 0;
            }
            // DoCopyFile sets the archive bit unless CopyAttrs is enabled.
            // Apply ordinary flags to the verified staging handle before publication.
            constexpr DWORD ordinary = FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM |
                FILE_ATTRIBUTE_ARCHIVE | FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_NOT_CONTENT_INDEXED;
            // CopyFileExW can inherit indexing from the destination directory.
            // Preserve these source flags even for clipboard/default tree copies;
            // the resolved optical policy may still clear READONLY at publication.
            constexpr DWORD retained = FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_NOT_CONTENT_INDEXED;
            const bool copyBasicFileAttributes = policy && policy->copyBasicFileAttributes;
            const DWORD basicMask = copyBasicFileAttributes ? ordinary : retained;
            DWORD desired = entry.info.dwFileAttributes & basicMask;
            if (copyBasicFileAttributes && !policy->preserveFileArchive)
                desired |= FILE_ATTRIBUTE_ARCHIVE;
            // A data-file rename can set ARCHIVE again, even when a query
            // on the rename handle reported it clear. Avoid that rename
            // only when CopyAttrs requires a clear archive bit. The root
            // remains unpublished until every child is complete.
            const bool copyWithoutInnerRename = copyBasicFileAttributes && policy->preserveFileArchive &&
                !(desired & FILE_ATTRIBUTE_ARCHIVE);
            if (copySecurity)
            {
                error = security[index].Verify(locked.handles[index]);
                if (error != ERROR_SUCCESS)
                    return false;
            }
            if (!TryCopyUnicodeFileNoOverwrite(entry.path, staged[index], error, &entry.info,
                    preserveStreams ? &copied : nullptr, policy && policy->ignoreAlternateStreams,
                    policy && policy->clearReadOnly, basicMask, desired,
                    copyFileCompression ? &compression : nullptr,
                    copySecurity ? &security[index] : nullptr, copyWithoutInnerRename))
                return false;
            if (preserveStreams && (copied == INVALID_HANDLE_VALUE || !checkStreams(index, copied)))
            {
                if (copied == INVALID_HANDLE_VALUE)
                    error = ERROR_INVALID_HANDLE;
                return false;
            }
            if (copyWithoutInnerRename)
            {
                // Check the independently visible flags after all copy/data
                // handles have closed, not just the handle's metadata view.
                // This is read-only and still inside the unpublished tree.
                copyGuard.Close();
                std::wstring path;
                if (!UnicodeFileOperationsDetail::TryGetExtendedPath(staged[index], path, error))
                    return false;
                const DWORD attributes = GetFileAttributesW(path.c_str());
                if (attributes == INVALID_FILE_ATTRIBUTES)
                {
                    error = GetLastError();
                    return false;
                }
                const DWORD expected = policy->clearReadOnly ? desired & ~FILE_ATTRIBUTE_READONLY : desired;
                if ((attributes & (basicMask | FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != expected)
                {
                    error = ERROR_INVALID_DATA;
                    return false;
                }
            }
        }
    }
    const auto applyMetadata = [&](std::size_t index, HANDLE directory)
    {
        const auto& sourceInfo = tree[index].info;
        if (copySecurity)
        {
            error = security[index].Verify(directory);
            if (error == ERROR_SUCCESS)
                error = security[index].Verify(locked.handles[index]);
            if (error != ERROR_SUCCESS)
                return false;
        }
        if (preserveCompression)
        {
            BY_HANDLE_FILE_INFORMATION current{};
            if (!GetFileInformationByHandle(directory, &current))
            {
                error = GetLastError();
                return false;
            }
            if ((current.dwFileAttributes & FILE_ATTRIBUTE_COMPRESSED) !=
                (sourceInfo.dwFileAttributes & FILE_ATTRIBUTE_COMPRESSED))
            {
                error = ERROR_INVALID_DATA;
                return false;
            }
        }
        if (copyBasicAttributes)
        {
            // The original DoCreateDir applies ordinary attributes even
            // without CopyAttrs. Compression was set before the children; EFS is separate.
            constexpr DWORD mask = FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM |
                FILE_ATTRIBUTE_ARCHIVE | FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_NOT_CONTENT_INDEXED;
            DWORD desired = sourceInfo.dwFileAttributes & mask;
            if (policy->clearReadOnly)
                desired &= ~FILE_ATTRIBUTE_READONLY;
            if (!UnicodeFileOperationsDetail::SetVerifiedCopyBasicAttributes(
                    directory, desired, mask, error))
                return false;
        }
        // Match ocCopyDirTime: apply last-write after all child operations.
        if (preserveTime && !SetFileTime(directory, nullptr, nullptr, &sourceInfo.ftLastWriteTime))
        {
            error = GetLastError();
            return false;
        }
        return true;
    };
    if (retainDirectories)
    {
        for (std::size_t index = tree.size(); index > 1; --index)
        {
            const HANDLE directory = directories.values[index - 1];
            if (directory != INVALID_HANDLE_VALUE &&
                ((preserveStreams && !checkStreams(index - 1, directory)) ||
                 !applyMetadata(index - 1, directory)))
                return false;
        }
        // Some filesystems reject renaming with open descendant handles.
        directories.Close();
    }
    if (!copySecurity)
    {
        CloseHandle(stageGuard.handle);
        stageGuard.handle = CreateFileW(stagePath.c_str(),
            DELETE | FILE_READ_ATTRIBUTES | (retainDirectories ? FILE_WRITE_ATTRIBUTES : 0), FILE_SHARE_READ,
            nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        if (stageGuard.handle == INVALID_HANDLE_VALUE)
        {
            error = GetLastError();
            return false;
        }
    }
    // With Copy Security, keep the original DELETE/ACL handle through root
    // publication: reopening after installing the requested DACL may fail.
    BY_HANDLE_FILE_INFORMATION published{};
    if (!GetFileInformationByHandle(stageGuard.handle, &published))
    {
        error = GetLastError();
        return false;
    }
    if ((published.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != FILE_ATTRIBUTE_DIRECTORY ||
        published.dwVolumeSerialNumber != stageInfo.dwVolumeSerialNumber ||
        published.nFileIndexHigh != stageInfo.nFileIndexHigh || published.nFileIndexLow != stageInfo.nFileIndexLow ||
        (!published.nFileIndexHigh && !published.nFileIndexLow))
    {
        error = ERROR_FILE_INVALID;
        return false;
    }
    if (preserveStreams && !checkStreams(0, stageGuard.handle))
        return false;
    if (retainDirectories && !applyMetadata(0, stageGuard.handle))
        return false;
    // Recheck the named parent against the retained identity before the
    // no-overwrite publication; this is not a handle-relative traversal.
    if (!verifyTarget())
        return false;
    // Never clean an unverified subtree after a publication failure.
    const bool success = UnicodeFileOperationsDetail::TryRenameOpenFileNoOverwrite(
        stageGuard.handle, finalPath, error);
    if (success && publishedTree)
        *publishedTree = true;
    return success;
}

inline bool TryTransferUnicodeClipboardFiles(const std::vector<Utf16DiskPath>& files,
                                             const Utf16DiskPath& directory, DWORD effect,
                                             std::size_t& completed, DWORD& error,
                                             const std::vector<BY_HANDLE_FILE_INFORMATION>* expectedSources = nullptr)
{
    completed = 0;
    error = ERROR_INVALID_PARAMETER;
    if (files.empty() || files.size() > 16 ||
        (expectedSources != nullptr && expectedSources->size() != files.size()))
        return false;
    if (effect != DROPEFFECT_COPY && effect != DROPEFFECT_MOVE)
    {
        error = ERROR_NOT_SUPPORTED;
        return false;
    }
    DWORD destinationVolume = 0;
    std::wstring destinationVolumeName;
    if (effect == DROPEFFECT_MOVE)
    {
        std::wstring extendedDirectory;
        if (!UnicodeFileOperationsDetail::TryGetExtendedPath(directory, extendedDirectory, error))
            return false;
        const HANDLE target = CreateFileW(extendedDirectory.c_str(), FILE_READ_ATTRIBUTES,
                                         FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                         nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
        if (target == INVALID_HANDLE_VALUE)
        {
            error = GetLastError();
            return false;
        }
        BY_HANDLE_FILE_INFORMATION info{};
        const BOOL inspected = GetFileInformationByHandle(target, &info);
        error = inspected ? ERROR_DIRECTORY : GetLastError();
        if (inspected)
            destinationVolumeName = UnicodeClipboardVolumeName(target);
        CloseHandle(target);
        if (!inspected || !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            return false;
        destinationVolume = info.dwVolumeSerialNumber;
    }

    constexpr ULONGLONG maxSynchronousBytes = 16ULL * 1024 * 1024;
    ULONGLONG totalBytes = 0;
    struct SourceGuard
    {
        std::vector<HANDLE> handles;
        ~SourceGuard()
        {
            for (HANDLE handle : handles)
                CloseHandle(handle);
        }
    } sources;
    sources.handles.reserve(files.size());

    struct Destination
    {
        std::wstring name;
        Utf16DiskPath path;
        BY_HANDLE_FILE_INFORMATION sourceInfo{};
        bool copyThenDelete = false;
    };
    std::vector<Destination> destinations;
    destinations.reserve(files.size());
    for (std::size_t fileIndex = 0; fileIndex < files.size(); ++fileIndex)
    {
        const auto& file = files[fileIndex];
        std::wstring source;
        if (!UnicodeFileOperationsDetail::TryGetExtendedPath(file, source, error))
            return false;
        Destination target;
        const HANDLE handle = OpenUnicodeClipboardSource(source, effect, target.sourceInfo, error, false, true);
        if (handle == INVALID_HANDLE_VALUE)
            return false;
        // A GUI operation can retain the exact file ID selected before its
        // modal confirmation; never copy/delete a different file later
        // substituted at the same path, even with identical bytes.
        if (expectedSources != nullptr &&
            !UnicodeFileOperationsDetail::IsSameRegularFile(
                (*expectedSources)[fileIndex], target.sourceInfo))
        {
            CloseHandle(handle);
            error = ERROR_FILE_INVALID;
            return false;
        }
        sources.handles.push_back(handle);
        if (effect == DROPEFFECT_MOVE)
        {
            const auto sourceVolumeName = UnicodeClipboardVolumeName(handle);
            target.copyThenDelete = target.sourceInfo.dwVolumeSerialNumber != destinationVolume ||
                (!sourceVolumeName.empty() && !destinationVolumeName.empty() &&
                 sourceVolumeName != destinationVolumeName);
        }
        if (target.copyThenDelete)
        {
            BY_HANDLE_FILE_INFORMATION readableInfo{};
            const HANDLE readable = OpenUnicodeClipboardSource(source, DROPEFFECT_COPY, readableInfo, error, true);
            if (readable == INVALID_HANDLE_VALUE)
                return false;
            const bool sameFile = UnicodeFileOperationsDetail::IsSameRegularFile(target.sourceInfo, readableInfo);
            CloseHandle(handle);
            sources.handles.back() = readable;
            if (!sameFile)
            {
                error = ERROR_FILE_INVALID;
                return false;
            }
            target.sourceInfo = readableInfo;
        }
        if (target.copyThenDelete ||
            (effect == DROPEFFECT_COPY && !(target.sourceInfo.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)))
        {
            const ULONGLONG bytes = (static_cast<ULONGLONG>(target.sourceInfo.nFileSizeHigh) << 32) |
                                    target.sourceInfo.nFileSizeLow;
            if (bytes > maxSynchronousBytes - totalBytes)
            {
                error = ERROR_FILE_TOO_LARGE;
                return false;
            }
            totalBytes += bytes;
        }

        const auto& absolute = file.Value();
        const auto component = std::u16string_view(absolute).substr(absolute.find_last_of(u'\\') + 1);
        Utf16FileName name;
        Utf16PathError pathError;
        if (!Utf16FileName::TryCreate(component, name, pathError) ||
            !directory.TryAppend(name, target.path, pathError))
        {
            error = pathError == Utf16PathError::PathTooLong ? ERROR_FILENAME_EXCED_RANGE : ERROR_INVALID_NAME;
            return false;
        }
        target.name.assign(component.begin(), component.end());
        for (const auto& existing : destinations)
        {
            if (CompareStringOrdinal(existing.name.c_str(), -1, target.name.c_str(), -1, TRUE) == CSTR_EQUAL)
            {
                error = ERROR_DUP_NAME;
                return false;
            }
        }
        std::wstring extendedTarget;
        if (!UnicodeFileOperationsDetail::TryGetExtendedPath(target.path, extendedTarget, error))
            return false;
        if (GetFileAttributesW(extendedTarget.c_str()) != INVALID_FILE_ATTRIBUTES)
        {
            error = ERROR_FILE_EXISTS;
            return false;
        }
        error = GetLastError();
        if (error != ERROR_FILE_NOT_FOUND)
            return false;
        destinations.push_back(std::move(target));
    }

    ULONGLONG remainingBytes = maxSynchronousBytes - totalBytes;
    for (std::size_t index = 0; index < files.size(); ++index)
    {
        const auto& destination = destinations[index];
        const bool success = effect == DROPEFFECT_COPY
            ? (destination.sourceInfo.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                ? CopyUnicodeClipboardTree(files[index], directory, destination.path, remainingBytes, error)
                : TryCopyUnicodeFileNoOverwrite(files[index], destination.path, error, &destination.sourceInfo)
            : destination.copyThenDelete
                ? MoveUnicodeClipboardFileByCopy(files[index], destination.path, destination.sourceInfo, error)
                : RenameUnicodeClipboardSource(sources.handles[index], destination.path, error);
        if (!success)
        {
            // Each rename is atomic. Undo earlier moves if a later one fails.
            // A new file at an original name is never overwritten during rollback.
            if (effect == DROPEFFECT_MOVE)
            {
                for (std::size_t moved = index; moved > 0; --moved)
                {
                    DWORD rollbackError;
                    if (!destinations[moved - 1].copyThenDelete &&
                        RenameUnicodeClipboardSource(sources.handles[moved - 1], files[moved - 1], rollbackError))
                        --completed;
                }
            }
            return false;
        }
        ++completed;
    }
    return true;
}
} // namespace Salamander

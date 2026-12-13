// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/plugins/shared/spl_unicode.h"
#include "../../src/plugins/zip/zip_utf8.h"
#include "../../src/plugins/zip/zip64_records.h"
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <string>

using namespace SalamanderSdk;
static std::wstring expected;
static int viewCalls = 0;
static int mode = 0;

static BOOL WINAPI CanView(const WCHAR* name)
{
    return name && expected == name;
}

static BOOL WINAPI View(const WCHAR* name, int, int, int, int, UINT, BOOL,
                        BOOL, HANDLE*, BOOL*, CSalamanderPluginViewerData*, int, int)
{
    ++viewCalls;
    return CanView(name);
}

static BOOL WINAPI Query(DWORD version, DWORD capacity, UnicodeViewerV1* table)
{
    if (version != UnicodeViewerVersion1 || capacity != sizeof(*table) || !table)
        return FALSE;
    table->Size = static_cast<DWORD>(sizeof(*table));
    table->Version = version;
    table->CanViewFileW = CanView;
    table->ViewFileW = View;
    if (mode == 1) return FALSE;
    if (mode == 2) table->Version++;
    if (mode == 3) table->Size--;
    if (mode == 4) table->ViewFileW = nullptr;
    if (mode == 5) table->CanViewFileW = nullptr;
    return TRUE;
}

static_assert(sizeof(UnicodeArchiveMemberV1) == 60 + sizeof(void*));
static_assert(offsetof(UnicodeArchiveMemberV1, Path) == 8);
static_assert(offsetof(UnicodeArchiveMemberV1, UnpackedSize) == 8 + sizeof(void*));
static_assert(sizeof(UnicodeArchiveOutputV1) == 4 + 3 * sizeof(void*));
static_assert(sizeof(UnicodeArchiveListingV1) == 8 + sizeof(void*));
static_assert(sizeof(UnicodeArchiveExtractionV1) == 8 + sizeof(void*));
static_assert(sizeof(UnicodeArchivePanelListingV1) == 8 + sizeof(void*));
static_assert(sizeof(UnicodeArchivePanelListingV2) == 8 + sizeof(void*));
static_assert(sizeof(UnicodeArchivePanelListingV3) == 8 + sizeof(void*));
static_assert(offsetof(UnicodeArchivePanelListingV3, ListPanelIfRequiredW) == 8);
static_assert(sizeof(UnicodeArchiveCreationV1) == 8 + sizeof(void*));
static_assert(offsetof(UnicodeArchiveCreationV1, CreateArchiveW) == 8);
static_assert(sizeof(UnicodeArchiveDeletionV1) == 8 + sizeof(void*));
static_assert(offsetof(UnicodeArchiveDeletionV1, DeleteMembersW) == 8);

static BOOL WINAPI ListArchive(const WCHAR*, UnicodeArchiveMemberSinkV1, void*)
{
    return TRUE;
}

static BOOL WINAPI ExtractArchive(CSalamanderForOperationsAbstract*, const WCHAR*,
                                  const UnicodeArchiveMemberV1*, DWORD, const UnicodeArchiveOutputV1*)
{
    return TRUE;
}

static BOOL WINAPI ListPanel(const WCHAR*, UnicodeArchivePanelMemberSinkV1,
                             void*, CPluginDataInterfaceAbstract**)
{
    return TRUE;
}

static BOOL WINAPI ListPanelOrLegacy(const char*, CSalamanderDirectoryAbstract*,
                                     UnicodeArchivePanelMemberSinkV1, void*, BOOL*,
                                     CPluginDataInterfaceAbstract**)
{
    return TRUE;
}

static BOOL WINAPI SelectWidePanel(const WCHAR*, UnicodeArchivePanelMemberSinkV1,
                                   void*, BOOL*, CPluginDataInterfaceAbstract**)
{
    return TRUE;
}

static BOOL WINAPI CreateArchive(CSalamanderForOperationsAbstract*, const WCHAR*, HANDLE, const WCHAR*)
{
    return TRUE;
}

static BOOL WINAPI DeleteArchiveMembers(CSalamanderForOperationsAbstract*, const WCHAR*,
                                        CPluginDataInterfaceAbstract*, const UnicodeArchiveMemberV1*,
                                        DWORD, const DWORD*, DWORD)
{
    return TRUE;
}

enum class ArchiveReply { Valid, Rejected, WrongVersion, WrongSize, MissingCallback };
static ArchiveReply archiveReply = ArchiveReply::Valid;

template <typename Table>
static BOOL FillArchiveQuery(DWORD version, DWORD capacity, Table* table, Table valid)
{
    if (version != valid.Version || capacity != valid.Size || !table)
        return FALSE;
    *table = valid;
    switch (archiveReply)
    {
    case ArchiveReply::Rejected: return FALSE;
    case ArchiveReply::WrongVersion: ++table->Version; break;
    case ArchiveReply::WrongSize: --table->Size; break;
    case ArchiveReply::MissingCallback: *table = {valid.Size, valid.Version, nullptr}; break;
    case ArchiveReply::Valid: break;
    }
    return TRUE;
}

static BOOL WINAPI QueryArchiveListing(DWORD version, DWORD capacity, UnicodeArchiveListingV1* table)
{
    return FillArchiveQuery(version, capacity, table, {static_cast<DWORD>(sizeof(*table)), 1, ListArchive});
}

static BOOL WINAPI QueryArchiveExtraction(DWORD version, DWORD capacity, UnicodeArchiveExtractionV1* table)
{
    return FillArchiveQuery(version, capacity, table, {static_cast<DWORD>(sizeof(*table)), 1, ExtractArchive});
}

static BOOL WINAPI QueryArchiveCreation(DWORD version, DWORD capacity, UnicodeArchiveCreationV1* table)
{
    return FillArchiveQuery(version, capacity, table, {static_cast<DWORD>(sizeof(*table)), 1, CreateArchive});
}

static BOOL WINAPI QueryArchiveDeletion(DWORD version, DWORD capacity, UnicodeArchiveDeletionV1* table)
{
    return FillArchiveQuery(version, capacity, table, {static_cast<DWORD>(sizeof(*table)), 1, DeleteArchiveMembers});
}

static BOOL WINAPI QueryArchivePanel(DWORD version, DWORD capacity, UnicodeArchivePanelListingV1* table)
{
    if (version == 3)
    {
        return FillArchiveQuery(version, capacity, reinterpret_cast<UnicodeArchivePanelListingV3*>(table),
                                {static_cast<DWORD>(sizeof(UnicodeArchivePanelListingV3)), 3, SelectWidePanel});
    }
    if (version == 2)
    {
        return FillArchiveQuery(version, capacity, reinterpret_cast<UnicodeArchivePanelListingV2*>(table),
                                {static_cast<DWORD>(sizeof(UnicodeArchivePanelListingV2)), 2, ListPanelOrLegacy});
    }
    return FillArchiveQuery(version, capacity, table, {static_cast<DWORD>(sizeof(*table)), 1, ListPanel});
}

template <typename Table, typename QueryFunction, typename Callback>
static bool ArchiveNegotiationRejectsIncompleteTables(bool (*negotiate)(QueryFunction, Table&),
                                                       QueryFunction query, DWORD version,
                                                       Callback Table::* operation, Callback expectedCallback)
{
    archiveReply = ArchiveReply::Valid;
    Table output{};
    if (!negotiate(query, output) || output.Size != sizeof(output) ||
        output.Version != version || output.*operation != expectedCallback)
        return false;

    const Table accepted = output;
    const auto cleared = [&] { return !output.Size && !output.Version && !(output.*operation); };
    if (negotiate(nullptr, output) || !cleared())
        return false;

    for (const auto invalid : {ArchiveReply::Rejected, ArchiveReply::WrongVersion,
                               ArchiveReply::WrongSize, ArchiveReply::MissingCallback})
    {
        output = accepted;
        archiveReply = invalid;
        if (negotiate(query, output) || !cleared())
            return false;
    }
    return true;
}

static bool UnicodeArchiveTablesNegotiateIndependently()
{
    const auto report = [](const char* table, bool valid) {
        if (!valid)
            std::fprintf(stderr, "FAIL: Unicode archive %s table negotiation\n", table);
        return valid;
    };
    bool ok = report("listing V1", ArchiveNegotiationRejectsIncompleteTables(NegotiateUnicodeArchiveListingV1,
        QueryArchiveListing, 1, &UnicodeArchiveListingV1::ListMembersW, ListArchive));
    ok &= report("extraction V1", ArchiveNegotiationRejectsIncompleteTables(NegotiateUnicodeArchiveExtractionV1,
        QueryArchiveExtraction, 1, &UnicodeArchiveExtractionV1::ExtractFilesW, ExtractArchive));
    ok &= report("panel V1", ArchiveNegotiationRejectsIncompleteTables(NegotiateUnicodeArchivePanelListingV1,
        QueryArchivePanel, 1, &UnicodeArchivePanelListingV1::ListPanelW, ListPanel));
    ok &= report("panel V2", ArchiveNegotiationRejectsIncompleteTables(NegotiateUnicodeArchivePanelListingV2,
        QueryArchivePanel, 2, &UnicodeArchivePanelListingV2::ListPanelOrLegacy, ListPanelOrLegacy));
    ok &= report("panel V3", ArchiveNegotiationRejectsIncompleteTables(NegotiateUnicodeArchivePanelListingV3,
        QueryArchivePanel, 3, &UnicodeArchivePanelListingV3::ListPanelIfRequiredW, SelectWidePanel));
    ok &= report("create V1", ArchiveNegotiationRejectsIncompleteTables(NegotiateUnicodeArchiveCreationV1,
        QueryArchiveCreation, 1, &UnicodeArchiveCreationV1::CreateArchiveW, CreateArchive));
    ok &= report("delete V1", ArchiveNegotiationRejectsIncompleteTables(NegotiateUnicodeArchiveDeletionV1,
        QueryArchiveDeletion, 1, &UnicodeArchiveDeletionV1::DeleteMembersW, DeleteArchiveMembers));
    return ok;
}

static bool ZipExplicitUtf8Path_PreservesUnicodeAndAppliesLegacyPathRules()
{
    const char member[] = "// folder //\xE8\xA1\xA8/\xF0\x9F\x9A\x80/e\xCC\x81?.txt ";
    std::wstring name;
    bool directory = true;
    return ZipName::DecodeExplicitUtf8Path(member, sizeof(member) - 1, name, directory) &&
           name == L"_folder_\\\u8868\\\U0001F680\\e\u0301_.txt_" && !directory;
}

static bool ZipExplicitUtf8Path_DistinguishesDirectoryMarkerFromNameBytes()
{
    const char member[] = "\xE8\xA1\xA8\\ //";
    const char separators[] = "/\\/";

    std::wstring name;
    bool directory = false;
    if (!ZipName::DecodeExplicitUtf8Path(member, sizeof(member) - 1, name, directory) ||
        name != L"\u8868\\_" || !directory)
        return false;

    return !ZipName::DecodeExplicitUtf8Path(separators, sizeof(separators) - 1, name, directory) &&
           name.empty() && !directory;
}

static bool Zip64EndRecord_ReadsOnlyItsDeclaredFixedRecords()
{
    using Zip64::EndRecordResult;
    CZip64EOCentrDirRecord header{};
    header.Signature = SIG_ZIP64EOCENTRDIR;
    header.Size = 44;
    CZip64EOCentrDirRecordVer2 extension{};
    CZip64EOCentrDirRecord actual{};
    unsigned reads = 0;

    const auto read = [&](auto& destination) {
        ++reads;
        if (reads == 1 && sizeof(destination) == 56)
            std::memcpy(&destination, &header, sizeof(header));
        else if (reads == 2 && sizeof(destination) == 28)
            std::memcpy(&destination, &extension, sizeof(extension));
        else
            return false;
        return true;
    };
    if (Zip64::ReadEndRecord(read, 56, actual) != EndRecordResult::Complete || reads != 1)
        return false;

    header.Size = 72;
    reads = 0;
    if (Zip64::ReadEndRecord(read, 84, actual) != EndRecordResult::Complete || reads != 2)
        return false;

    reads = 0;
    if (Zip64::ReadEndRecord(read, 83, actual) != EndRecordResult::Invalid || reads != 1)
        return false;

    extension.AlgID = 0x660e;
    reads = 0;
    return Zip64::ReadEndRecord(read, 84, actual) == EndRecordResult::UnsupportedDirectoryEncoding &&
           reads == 2;
}

static bool Zip64MemberFields_RelocatesTheResolvedHeaderOffset()
{
    const char fields[] = {
        0x55, 0x54, 1, 0, 0,  // Unrelated field precedes the ZIP64 record.
        1, 0, 8, 0, 0x20, 0, 0, 0, 1, 0, 0, 0
    };
    Zip64::MemberFields member{42, 17, 0xFFFFFFFF, 0};

    const bool resolved = Zip64::ResolveMemberFields({fields, sizeof(fields)}, 512, member);

    return resolved && member.HeaderOffset == 0x100000220ULL &&
           member.UnpackedSize == 42 && member.PackedSize == 17 && member.StartDisk == 0;
}

static bool Zip64MemberFields_ReadsOnlyFieldsMarkedInTheCentralHeader()
{
    const char fields[] = {1, 0, 12, 0, 0x10, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0};
    Zip64::MemberFields member{42, 0xFFFFFFFF, 32, 0xFFFF};

    const bool resolved = Zip64::ResolveMemberFields({fields, sizeof(fields)}, 512, member);

    return resolved && member.UnpackedSize == 42 && member.PackedSize == 0x200000010ULL &&
           member.HeaderOffset == 544 && member.StartDisk == 3;
}

static bool Zip64MemberFields_WhenARequiredFieldIsMissing_LeavesTheInputIntact()
{
    const char fields[] = {1, 0, 8, 0, 0x10, 0, 0, 0, 2, 0, 0, 0};
    Zip64::MemberFields member{0xFFFFFFFF, 27, 0xFFFFFFFF, 0};

    const bool resolved = Zip64::ResolveMemberFields({fields, sizeof(fields)}, 512, member);

    return !resolved && member.UnpackedSize == 0xFFFFFFFF && member.PackedSize == 27 &&
           member.HeaderOffset == 0xFFFFFFFF && member.StartDisk == 0;
}

static bool Zip64MemberFields_WithoutMarkers_RelocatesTheClassicOffset()
{
    Zip64::MemberFields member{42, 17, 32, 0};

    const bool resolved = Zip64::ResolveMemberFields({}, 512, member);

    return resolved && member.HeaderOffset == 544 && member.UnpackedSize == 42 &&
           member.PackedSize == 17 && member.StartDisk == 0;
}

static bool ZipUnicodePathExtra_SelectsOnlyMatchingVersionOneData()
{
    const std::string raw = "123456789"; // Standard CRC-32 check value: CBF43926.
    const std::string utf8 = "\xE6\x9D\xB1\xE4\xBA\xAC-\xF0\x9F\x98\x80.txt";
    const char prefix[] = {0x75, 0x70, 20, 0, 1, 0x26, 0x39, static_cast<char>(0xf4), static_cast<char>(0xcb)};
    std::string fields("\x55\x54\x01\x00\0", 5); // Another extra field first.
    fields.append(prefix, sizeof(prefix));
    fields += utf8;
    const auto checksum = [&](std::string_view name) -> DWORD {
        return name == raw ? 0xCBF43926 : 0;
    };

    const auto selected = ZipName::FindExplicitUtf8Name(raw, false, fields, checksum);
    std::wstring name;
    if (!selected || *selected != utf8 ||
        !ZipName::DecodeExplicitUtf8(selected->data(), static_cast<int>(selected->size()), name) ||
        name != L"\u6771\u4EAC-\U0001F600.txt")
        return false;
    if (ZipName::FindExplicitUtf8Name(raw, true, fields, checksum) != raw ||
        ZipName::FindExplicitUtf8Name("renamed", false, fields, checksum) ||
        ZipName::FindExplicitUtf8Name(raw, false, std::string_view(fields).substr(0, fields.size() - 1), checksum))
        return false;

    auto unknownVersion = fields;
    unknownVersion[9] = 2;
    if (ZipName::FindExplicitUtf8Name(raw, false, unknownVersion, checksum))
        return false;

    fields += fields.substr(5); // Identical copies agree on the Unicode path.
    if (ZipName::FindExplicitUtf8Name(raw, false, fields, checksum) != utf8)
        return false;
    fields.back() = 'X';
    const auto conflict = ZipName::FindExplicitUtf8Name(raw, false, fields, checksum);
    return conflict && conflict->empty();
}

int main()
{
    if (!UnicodeArchiveTablesNegotiateIndependently())
    {
        std::fputs("FAIL: Unicode archive SDK accepted a malformed table or retained an old callback\n", stderr);
        return 14;
    }
    std::puts("PASS: optional Unicode archive listing, panel V1/V2/V3, extraction, creation and deletion table contracts");
    if (!Zip64MemberFields_RelocatesTheResolvedHeaderOffset() ||
        !Zip64MemberFields_ReadsOnlyFieldsMarkedInTheCentralHeader() ||
        !Zip64MemberFields_WhenARequiredFieldIsMissing_LeavesTheInputIntact() ||
        !Zip64MemberFields_WithoutMarkers_RelocatesTheClassicOffset())
    {
        std::fputs("FAIL: ZIP64 member header offset was not resolved before relocation\n", stderr);
        return 13;
    }
    std::puts("PASS: ZIP64 member header offset is resolved before relocation");
    if (!ZipUnicodePathExtra_SelectsOnlyMatchingVersionOneData())
    {
        std::fputs("FAIL: the ZIP Unicode Path extra was not validated and selected correctly\n", stderr);
        return 12;
    }
    std::puts("PASS: ZIP Unicode Path extras are selected only with matching version and name CRC");
    if (!Zip64EndRecord_ReadsOnlyItsDeclaredFixedRecords())
    {
        std::fputs("FAIL: ZIP64 reader requested a wrong record size or accepted an incomplete record\n", stderr);
        return 11;
    }
    std::puts("PASS: ZIP64 fixed records are read within declared and available bytes");
    if (!ZipExplicitUtf8Path_PreservesUnicodeAndAppliesLegacyPathRules())
    {
        std::fputs("FAIL: explicit ZIP UTF-8 path normalization lost the expected name\n", stderr);
        return 9;
    }
    if (!ZipExplicitUtf8Path_DistinguishesDirectoryMarkerFromNameBytes())
    {
        std::fputs("FAIL: explicit ZIP UTF-8 directory marker was misread\n", stderr);
        return 10;
    }
    std::puts("PASS: explicit ZIP UTF-8 paths preserve exact UTF-16 characters and ZIP path rules");
    const char astral[] = "\xF0\x9F\x9A\x80";
    const char embeddedNull[] = {'a', '\0', 'b'};
    const char overlong[] = "\xC0\xAF";
    std::wstring zipName;
    if (!ZipName::DecodeExplicitUtf8(astral, sizeof(astral) - 1, zipName) || zipName != L"\U0001F680" ||
        ZipName::DecodeExplicitUtf8(astral, sizeof(astral) - 2, zipName) ||
        ZipName::DecodeExplicitUtf8(embeddedNull, sizeof(embeddedNull), zipName) ||
        ZipName::DecodeExplicitUtf8(overlong, sizeof(overlong) - 1, zipName))
        return 7;
    std::string archiveAlias;
    if (!ZipName::ToLegacyNameExact(L"plain.txt", archiveAlias) || archiveAlias != "plain.txt")
        return 8;
    std::puts("PASS: explicit ZIP UTF-8 keeps supplementary characters and rejects malformed names");
    UnicodeViewerV1 table{};
    if (NegotiateUnicodeViewerV1(nullptr, table) || table.ViewFileW)
        return 1;
    expected = L"\\\\?\\C:\\";
    for (int i = 0; i < 4; ++i)
        expected += std::wstring(100, L'a') + L"\\";
    expected += L"\u6771\u4eac-\U0001f600.png";
    if (expected.size() <= MAX_PATH ||
        !NegotiateUnicodeViewerV1(Query, table) ||
        !table.CanViewFileW(expected.c_str()) ||
        table.CanViewFileW(L"C:\\wrong.png") ||
        !table.ViewFileW(expected.c_str(), 0, 0, 640, 480, SW_SHOW,
                         FALSE, FALSE, nullptr, nullptr, nullptr, -1, -1) ||
        viewCalls != 1)
        return 2;
    // A failed query must clear a previously negotiated table, not retain
    // stale callbacks into a different/unloaded module.
    for (int i = 1; i <= 5; ++i)
    {
        mode = 0;
        if (!NegotiateUnicodeViewerV1(Query, table))
            return 5;
        mode = i;
        if (NegotiateUnicodeViewerV1(Query, table) ||
            table.Size || table.Version || table.CanViewFileW || table.ViewFileW)
            return 6;
    }
    std::puts("PASS: optional Unicode viewer SDK negotiation and exact long UTF-16 callback identity");
    return 0;
}

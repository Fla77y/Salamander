// SPDX-License-Identifier: GPL-2.0-or-later
// Link the current UTF-16 rule and regex translation units. The small generated
// include supplies verbatim product dependencies, without a host or registry.
#include <array>
#include <iostream>
#include <cstdarg>
#include <map>
#include "../../src/plugins/renamer/precomp.h"
#include "renamer_unicode_product.inc"

CSalamanderGeneralAbstract* SG = NULL;
CSalamanderDebugAbstract* SalamanderDebug = NULL;
int SalamanderVersion = 0;

namespace
{
int checks = 0, failures = 0;
void Check(bool condition, const char* message)
{
    ++checks;
    if (!condition) { ++failures; std::cerr << "FAIL UTF-16: " << message << '\n'; }
}
WIN32_FIND_DATAW Metadata()
{
    WIN32_FIND_DATAW data{};
    data.dwFileAttributes = FILE_ATTRIBUTE_ARCHIVE;
    data.nFileSizeLow = 137;
    SYSTEMTIME time{};
    time.wYear = 2024; time.wMonth = 2; time.wDay = 29;
    time.wHour = 12; time.wMinute = 34; time.wSecond = 56;
    FILETIME local{};
    SystemTimeToFileTime(&time, &local);
    LocalFileTimeToFileTime(&local, &data.ftLastWriteTime);
    return data;
}

void Rules()
{
    // Arrange: exact Unicode identity, independent expected outputs.
    std::wstring root = L"C:\\" + std::wstring(150, L'a') + L"\\" + std::wstring(150, L'b');
    int length = static_cast<int>(root.size());
    CSourceFile file(Metadata(), (root + L"\\Ab-\u6771\u4eac-\U0001f600.txt").c_str());
    struct Row { const WCHAR* rule; const WCHAR* expected; };
    const Row rows[]{
        {L"prefix-$(OriginalName)", L"prefix-Ab-\u6771\u4eac-\U0001f600.txt"},
        {L"$(NamePart).$(ExtPart)", L"Ab-\u6771\u4eac-\U0001f600.txt"},
        {L"$(Name:upper)", L"AB-\u6771\u4eac-\U0001f600.TXT"},
        {L"$(Name:LoWeR)", L"ab-\u6771\u4eac-\U0001f600.txt"},
        {L"$(Name:3,6)", L"\u6771\u4eac-"},
        {L"$(Name:6,7)", L"\U0001f600"},
        {L"$(Name:999999999999999999999999)", L""},
        {L"\u5927\u962a-$(Counter:1,0.5,d,3,0)-$(Name)", L"\u5927\u962a-002-Ab-\u6771\u4eac-\U0001f600.txt"},
        {L"$(Date:yyyyMMdd)-$(Time:HHmmss)-$(Size)", L"20240229-123456-137"},
        {L"$$-$(Counter:15,1,X)", L"$-12"}
    };
    for (const auto& row : rows)
    {
        CRenamerOptions options;
        options.WideNewName = row.rule;
        RenamerWide::CRenamer renamer(root, length);
        WCHAR result[32768]{};
        // Act / Assert: actual product compiler and expander, no preview oracle.
        Check(renamer.SetOptions(&options) != FALSE, "compile variable rule");
        const int units = renamer.Rename(&file, 3, result, NULL);
        Check(units >= 0 && std::wstring(result) == row.expected, "exact variable expansion");
    }
    CRenamerOptions options;
    options.WideNewName = L"new-$(Name)";
    RenamerWide::CRenamer renamer(root, length);
    Check(renamer.SetOptions(&options) != FALSE, "compile full-path output rule");
    WCHAR result[32768]{}, *part = NULL;
    Check(renamer.Rename(&file, 0, result, &part) >= 0 &&
              result == root + L"\\new-Ab-\u6771\u4eac-\U0001f600.txt" && part == result + root.size() + 1,
          "long root and new-part offset are UTF-16 units");
    for (const WCHAR* bad : {L"$(Counter:1,1.5x)", L"$(Counter:1,1.2.3)", L"$(Missing)", L"$(Name:invalid)"})
    {
        options.WideNewName = bad;
        Check(!renamer.SetOptions(&options), "reject invalid variable grammar");
    }
    // Normalization forms remain different even under an unchanged rule.
    options.WideNewName = L"$(Name)";
    Check(renamer.SetOptions(&options) != FALSE, "compile unchanged name");
    for (const WCHAR* leaf : {L"caf\u00e9.txt", L"cafe\u0301.txt"})
    {
        CSourceFile distinct(Metadata(), (root + L"\\" + leaf).c_str());
        Check(renamer.Rename(&distinct, 0, result, NULL) >= 0 && wcscmp(result, leaf) == 0,
              "no normalization of file identity");
    }
}

void LegacyRuleCorpus()
{
    struct Row
    {
        const WCHAR *Case, *Old, *Rule, *Search, *Replace, *Expected;
        int Sensitive, Once, Whole, Regex, Exclude, NameCase, ExtCase, Counter, Valid;
    };
    const Row rows[]{
#include "renamer_legacy_rules.inc"
    };
    std::wstring root = L"C:\\test";
    int rootLength = static_cast<int>(root.size());
    for (const auto& row : rows)
    {
        // Arrange: exact independent expectations from the existing GUI suite.
        CRenamerOptions options;
        options.WideNewName = row.Rule;
        options.WideSearchFor = row.Search;
        options.WideReplaceWith = row.Replace;
        options.CaseSensitive = row.Sensitive;
        options.Global = !row.Once;
        options.WholeWords = row.Whole;
        options.RegExp = row.Regex;
        options.ExcludeExt = row.Exclude;
        options.FileCase = static_cast<CChangeCase>(row.NameCase);
        options.ExtCase = static_cast<CChangeCase>(row.ExtCase);
        RenamerWide::CRenamer engine(root, rootLength);
        CSourceFile file(Metadata(), (root + L"\\" + row.Old).c_str());
        // Act / Assert: actual new engine, with no preview-derived oracle.
        const bool valid = engine.SetOptions(&options) != FALSE;
        Check(valid == (row.Valid != 0), "legacy GUI corpus rule validity");
        if (valid && row.Valid)
        {
            WCHAR result[32768];
            const int length = engine.Rename(&file, row.Counter, result, FALSE, NULL);
            if (length < 0 || wcscmp(result, row.Expected) != 0)
                std::wcerr << L"Legacy corpus mismatch: " << row.Case << L" old=" << row.Old << L"\n";
            Check(length >= 0 && wcscmp(result, row.Expected) == 0, "legacy GUI corpus exact output");
        }
    }
}

void Expressions()
{
    // Arrange: exercise the same legacy grammar through its W instantiation.
    struct Row { const WCHAR* pattern; const WCHAR* replacement; const WCHAR* expected; };
    const Row rows[]{
        {L"(Ab)", L"$(1:UPPER)", L"AB-\u6771\u4eac.txt"},
        {L"(\u6771\u4eac)", L"${1}", L"Ab-\u6771\u4eac.txt"},
        {L"(?<=Ab-)\u6771\u4eac", L"\u5927\u962a", L"Ab-\u5927\u962a.txt"},
        {L"Ab(?=-)", L"xy", L"xy-\u6771\u4eac.txt"},
        {L"[\u6770-\u677f]+", L"\u5927", L"Ab-\u5927\u4eac.txt"},
        {L"([[:alpha:]]+)", L"$(1:lower)", L"ab-\u6771\u4eac.txt"}
    };
    std::wstring root = L"C:\\fixture";
    int rootLength = static_cast<int>(root.size());
    CSourceFile file(Metadata(), L"C:\\fixture\\Ab-\u6771\u4eac.txt");
    for (const auto& row : rows)
    {
        CRenamerOptions options;
        options.WideSearchFor = row.pattern;
        options.WideReplaceWith = row.replacement;
        options.RegExp = TRUE;
        RenamerWide::CRenamer renamer(root, rootLength);
        WCHAR result[32768]{};
        // Act / Assert.
        Check(renamer.SetOptions(&options) != FALSE, "compile legacy W regular expression");
        Check(renamer.Rename(&file, 0, result, NULL) >= 0 && wcscmp(result, row.expected) == 0,
              "exact W regex substitution");
    }
    CRenamerOptions many;
    for (int i = 0; i < 32; ++i) many.WideSearchFor += L"[a]";
    many.RegExp = TRUE;
    many.WideReplaceWith = L"ok";
    RenamerWide::CRenamer renamer(root, rootLength);
    Check(renamer.SetOptions(&many) != FALSE, "W bitmap expansion retains many-class grammar");
}

void ManualText()
{
    // Arrange: a hidden, owned native W edit; no clipboard or user windows.
    // Match IDE_MANUAL's ES_AUTOHSCROLL: otherwise this fixture introduces
    // visual wrapping that the original manual rename control does not use.
    HWND edit = CreateWindowExW(0, L"EDIT", L"", WS_POPUP | ES_MULTILINE | ES_AUTOHSCROLL,
                                0, 0, 100, 100, NULL, NULL, NULL, NULL);
    Check(edit != NULL && IsWindowUnicode(edit), "create owned W manual edit");
    if (!edit) return;
    const WCHAR* first = L"\u6771\u4eac-\U0001f600.txt";
    const WCHAR* second = L"\u5927\u962a-\U0001f98e.txt";
    const std::wstring text = std::wstring(first) + L"\r\n" + second;
    SetWindowTextW(edit, text.c_str());
    TBuffer<WCHAR> line;
    // Act / Assert: verbatim product reader, including its bounded line API.
    Check(ReadManualLineWide(edit, 0, line) == static_cast<int>(wcslen(first)) && wcscmp(line.Get(), first) == 0,
          "manual first Unicode line is exact");
    Check(ReadManualLineWide(edit, 1, line) == static_cast<int>(wcslen(second)) && wcscmp(line.Get(), second) == 0,
          "manual second Unicode line is exact");
    std::string bytes;
    RenamerWide::TextEncoding encoding;
    std::wstring decoded;
    Check(RenamerWide::ReadManualBytes(edit, TRUE, bytes, encoding) &&
          RenamerWide::DecodeText(bytes.data(), bytes.size(), encoding, decoded) && decoded == text,
          "external editor list roundtrips exact Unicode");
    Check(RenamerWide::ReadManualBytes(edit, FALSE, bytes, encoding) &&
          RenamerWide::DecodeText(bytes.data(), bytes.size(), encoding, decoded) && decoded == text,
          "external filter list roundtrips exact Unicode");
    SetWindowTextW(edit, L"previous");
    Check(RenamerWide::SetManualBytes(edit, bytes.data(), bytes.size(), encoding, TRUE) &&
          ReadManualLineWide(edit, 1, line) == static_cast<int>(wcslen(second)) && wcscmp(line.Get(), second) == 0,
          "external Unicode output updates manual list exactly");
    const char malformed[]{char(0xef), char(0xbb), char(0xbf), char(0xf0), char(0x28)};
    Check(!RenamerWide::SetManualBytes(edit, malformed, sizeof(malformed), encoding, TRUE) &&
          ReadManualLineWide(edit, 0, line) == static_cast<int>(wcslen(first)) && wcscmp(line.Get(), first) == 0,
          "malformed UTF-8 output leaves old manual list untouched");
    const char oddUtf16[]{char(0xff), char(0xfe), 'x'};
    Check(!RenamerWide::DecodeText(oddUtf16, sizeof(oddUtf16), encoding, decoded), "odd UTF-16 output rejected");
    const char embeddedNull[]{'a', 0, 'b'};
    Check(!RenamerWide::DecodeText(embeddedNull, sizeof(embeddedNull), RenamerWide::TextEncoding::Utf8, decoded),
          "embedded null output rejected");
    Check(RenamerWide::EncodeText(L"a.txt\r\nb.txt", RenamerWide::TextEncoding::Legacy, bytes) && bytes == "a.txt\r\nb.txt",
          "existing ASCII filter bytes remain unchanged");
    const std::wstring longest(32767, L'x');
    const BOOL longestSet = SetWindowTextW(edit, longest.c_str());
    const int longestRead = ReadManualLineWide(edit, 0, line);
    if (longestRead != 32767)
        std::cerr << "Manual boundary diagnostic: set=" << longestSet << " stored=" << GetWindowTextLengthW(edit)
                  << " lines=" << SendMessageW(edit, EM_GETLINECOUNT, 0, 0) << " read=" << longestRead << '\n';
    Check(longestRead == 32767 && longest == line.Get(), "manual 32767-unit line is complete");
    const std::wstring tooLong(32768, L'x');
    SetWindowTextW(edit, tooLong.c_str());
    const int oversizedRead = ReadManualLineWide(edit, 0, line);
    if (oversizedRead != -1)
        std::cerr << "Manual overflow diagnostic: stored=" << GetWindowTextLengthW(edit)
                  << " lines=" << SendMessageW(edit, EM_GETLINECOUNT, 0, 0) << " read=" << oversizedRead << '\n';
    Check(oversizedRead == -1, "manual oversized line is rejected without truncation");
    DestroyWindow(edit);
}

void WindowAdapter()
{
    // Arrange: only hidden controls owned by this test process.
    Check(InitializeWinLib("Renamer Unicode contracts", GetModuleHandleW(NULL)) != FALSE,
          "initialize actual WinLibLT");
    for (bool wide : {false, true})
    {
        HWND edit = wide ? CreateWindowExW(0, L"EDIT", L"", WS_POPUP, 0, 0, 100, 100, NULL, NULL, NULL, NULL) :
                           CreateWindowExA(0, "EDIT", "", WS_POPUP, 0, 0, 100, 100, NULL, NULL, NULL, NULL);
        CWindow adapter(ooStatic);
        adapter.AttachToWindow(edit);
        // Act / Assert: exact W dispatch and original static ownership.
        const WCHAR* expected = wide ? L"\u6771\u4eac-\U0001f600" : L"legacy text";
        WCHAR actual[100]{};
        Check(SetWindowTextW(edit, expected) && GetWindowTextW(edit, actual, _countof(actual)) > 0 &&
              wcscmp(actual, expected) == 0, "WinLib preserves matching A/W text dispatch");
        adapter.DetachWindow();
        Check(adapter.HWindow == NULL && IsWindow(edit), "detach retains original window and static object");
        adapter.AttachToWindow(edit);
        DestroyWindow(edit);
        Check(adapter.HWindow == NULL, "destroy clears static adapter handle");
    }
    ReleaseWinLib(GetModuleHandleW(NULL));
}

BOOL WINAPI MenuCanExecute(int id) { return id == 1; }
BOOL WINAPI MenuExecute(HWND, int, DWORD, const SalamanderSdk::UnicodeMenuSelectionV2*) { return FALSE; }
BOOL WINAPI MenuQuery(DWORD version, DWORD capacity, SalamanderSdk::UnicodeMenuV2* output)
{
    if (version != 2 || capacity != sizeof(*output) || !output) return FALSE;
    *output = {sizeof(*output), version, MenuCanExecute, MenuExecute};
    return TRUE;
}
BOOL WINAPI BrokenMenuQuery(DWORD version, DWORD, SalamanderSdk::UnicodeMenuV2* output)
{
    *output = {sizeof(*output) - 1, version, MenuCanExecute, MenuExecute};
    return TRUE;
}
void MenuNegotiation()
{
    // Arrange / Act / Assert: independent optional ABI, fail closed.
    SalamanderSdk::UnicodeMenuV2 extension{};
    Check(!SalamanderSdk::NegotiateUnicodeMenuV2(NULL, extension) && !extension.ExecuteMenuItemW,
          "old host without optional query is rejected safely");
    Check(SalamanderSdk::NegotiateUnicodeMenuV2(MenuQuery, extension) && extension.CanExecuteMenuItemW(1),
          "complete V2 menu contract is negotiated");
    Check(!SalamanderSdk::NegotiateUnicodeMenuV2(BrokenMenuQuery, extension) && !extension.ExecuteMenuItemW,
          "malformed V2 size never exposes a callback");
}

class MemoryRegistry : public CSalamanderRegistryAbstract
{
public:
    std::map<std::string, std::vector<BYTE>> Values;
    BOOL WINAPI ClearKey(HKEY) override { Values.clear(); return TRUE; }
    BOOL WINAPI CreateKey(HKEY, const char*, HKEY&) override { return FALSE; }
    BOOL WINAPI OpenKey(HKEY, const char*, HKEY&) override { return FALSE; }
    void WINAPI CloseKey(HKEY) override {}
    BOOL WINAPI DeleteKey(HKEY, const char*) override { return FALSE; }
    BOOL WINAPI DeleteValue(HKEY, const char* name) override { return Values.erase(name) != 0; }
    BOOL WINAPI GetValue(HKEY, const char* name, DWORD type, void* data, DWORD bytes) override
    {
        const auto found = Values.find(name);
        if (type != REG_BINARY || found == Values.end() || bytes < found->second.size()) return FALSE;
        memcpy(data, found->second.data(), found->second.size());
        return TRUE;
    }
    BOOL WINAPI SetValue(HKEY, const char* name, DWORD type, const void* data, DWORD bytes) override
    {
        if (type != REG_BINARY) return FALSE;
        const BYTE* begin = static_cast<const BYTE*>(data);
        Values[name] = std::vector<BYTE>(begin, begin + bytes);
        return TRUE;
    }
    BOOL WINAPI GetSize(HKEY, const char* name, DWORD type, DWORD& bytes) override
    {
        const auto found = Values.find(name);
        if (type != REG_BINARY || found == Values.end()) return FALSE;
        bytes = static_cast<DWORD>(found->second.size());
        return TRUE;
    }
};
void Persistence()
{
    // Arrange: an in-memory implementation of the unchanged registry ABI.
    MemoryRegistry registry;
    for (const WCHAR* text : {L"", L"\u6771\u4eac-\U0001f600", L"caf\u00e9", L"cafe\u0301"})
    {
        std::wstring actual = L"old";
        // Act / Assert: exact versioned UTF-16 bytes, independent of ACP.
        Check(RenamerWide::SaveString(NULL, "Rule", text, &registry) != FALSE, "save UTF-16 rule");
        Check(RenamerWide::LoadString(NULL, "Rule", actual, &registry) && actual == text, "roundtrip UTF-16 rule");
    }
    for (const std::vector<BYTE>& malformed : {std::vector<BYTE>{1}, std::vector<BYTE>{L'a', 0},
                                               std::vector<BYTE>{L'a', 0, 0, 0, L'b', 0, 0, 0}})
    {
        registry.Values["Rule.UTF16.v1"] = malformed;
        std::wstring unchanged = L"keep";
        Check(!RenamerWide::LoadString(NULL, "Rule", unchanged, &registry) && unchanged == L"keep",
              "malformed persistent rule retains current value");
    }
    char narrow[8] = "keep";
    Check(!RenamerWide::ToLegacy(std::wstring(100, L'x'), narrow, sizeof(narrow)) && strcmp(narrow, "keep") == 0,
          "legacy compatibility value is not truncated");
    Check(RenamerWide::ToLegacy(L"ascii", narrow, sizeof(narrow)) && strcmp(narrow, "ascii") == 0,
          "legacy ASCII compatibility value remains available");
}

bool WriteBytes(const std::wstring& file, const char* text)
{
    const auto api = RenamerWide::ApiPath(file.c_str());
    HANDLE handle = CreateFileW(api.c_str(), GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (handle == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    const BOOL ok = WriteFile(handle, text, static_cast<DWORD>(strlen(text)), &written, NULL);
    CloseHandle(handle);
    return ok && written == strlen(text);
}
std::string ReadBytes(const std::wstring& file)
{
    const auto api = RenamerWide::ApiPath(file.c_str());
    HANDLE handle = CreateFileW(api.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (handle == INVALID_HANDLE_VALUE) return std::string();
    char bytes[128]{};
    DWORD read = 0;
    const BOOL ok = ReadFile(handle, bytes, sizeof(bytes), &read, NULL);
    CloseHandle(handle);
    return ok ? std::string(bytes, read) : std::string();
}
void FileIdentity(const WCHAR* work)
{
    // Arrange: exclusively owned, nonrecursive fixture under this test's work.
    std::wstring root = std::wstring(work) + L"\\unicode-owned";
    std::vector<std::wstring> directories;
    Check(CreateDirectoryW(RenamerWide::ApiPath(root.c_str()).c_str(), NULL) != FALSE, "create owned root");
    directories.push_back(root);
    for (int i = 0; i < 3; ++i)
    {
        root += L"\\" + std::wstring(100, static_cast<WCHAR>(L'a' + i));
        Check(CreateDirectoryW(RenamerWide::ApiPath(root.c_str()).c_str(), NULL) != FALSE, "create long directory");
        directories.push_back(root);
    }
    const std::wstring source = root + L"\\\u6771\u4eac-\U0001f600.txt";
    const std::wstring target = root + L"\\\u5927\u962a-\U0001f98e.txt";
    const std::wstring collision = root + L"\\guard.txt";
    Check(WriteBytes(source, "first independent payload"), "create exact Unicode source");
    Check(WriteBytes(collision, "guard independent payload"), "create independent collision target");
    // Act / Assert: real product W I/O and inverse rename, with byte checks.
    DWORD error = 0;
    Check(RenamerWide::Move(source.c_str(), target.c_str(), &error) != FALSE, "rename Unicode long path");
    Check(ReadBytes(target) == "first independent payload" && RenamerWide::Attributes(source.c_str()) == INVALID_FILE_ATTRIBUTES,
          "exact target bytes and old name absent");
    Check(!RenamerWide::Move(target.c_str(), collision.c_str(), &error) &&
              (error == ERROR_ALREADY_EXISTS || error == ERROR_FILE_EXISTS), "collision is not overwritten");
    Check(ReadBytes(target) == "first independent payload" && ReadBytes(collision) == "guard independent payload",
          "negative rename retains both identities and bytes");
    Check(RenamerWide::Move(target.c_str(), source.c_str(), &error) != FALSE &&
              ReadBytes(source) == "first independent payload", "inverse rename restores exact source");
    DeleteFileW(RenamerWide::ApiPath(source.c_str()).c_str());
    DeleteFileW(RenamerWide::ApiPath(target.c_str()).c_str());
    DeleteFileW(RenamerWide::ApiPath(collision.c_str()).c_str());
    for (auto it = directories.rbegin(); it != directories.rend(); ++it)
        Check(RemoveDirectoryW(RenamerWide::ApiPath(it->c_str()).c_str()) != FALSE, "remove only owned empty directory");
}
}

int wmain(int argc, WCHAR** argv)
{
    if (argc != 2) return 2;
    Rules();
    LegacyRuleCorpus();
    Expressions();
    ManualText();
    WindowAdapter();
    MenuNegotiation();
    Persistence();
    FileIdentity(argv[1]);
    std::cout << "Renamer UTF-16 linked rules/regex and isolated I/O: " << checks - failures
              << " PASS / " << failures << " FAIL / " << checks << " checks\n";
    return failures ? 1 : 0;
}

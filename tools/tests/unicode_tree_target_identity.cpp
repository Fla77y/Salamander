// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/win32_unicode_clipboard_files.h"
#include <cstdio>
#include <filesystem>

namespace
{
using namespace Salamander;
namespace fs = std::filesystem;
std::wstring Extended(const std::wstring& path)
{
    std::wstring result;
    DWORD error = ERROR_SUCCESS;
    if (!TryMakeExtendedLengthPath(path.c_str(), result, error))
        return {};
    return result;
}
bool Own(const std::wstring& path, Utf16DiskPath& out)
{
    Utf16PathError error;
    return Utf16DiskPath::TryCreateAbsolute(std::u16string(path.begin(), path.end()), out, error);
}
bool Dir(const std::wstring& path)
{
    return CreateDirectoryW(Extended(path).c_str(), nullptr) != FALSE;
}
bool Payload(const std::wstring& path, BYTE value, bool write)
{
    const HANDLE file = CreateFileW(Extended(path).c_str(), write ? GENERIC_WRITE : GENERIC_READ,
        FILE_SHARE_READ, nullptr, write ? CREATE_NEW : OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    BYTE actual[2]{};
    DWORD count = 0;
    const bool ok = write ? WriteFile(file, &value, 1, &count, nullptr) && count == 1 :
        ReadFile(file, actual, sizeof(actual), &count, nullptr) && count == 1 && actual[0] == value;
    CloseHandle(file);
    return ok;
}
bool Identity(const std::wstring& path, BY_HANDLE_FILE_INFORMATION& info)
{
    // Independent Win32 query; do not use the product's parent helper.
    const HANDLE handle = CreateFileW(Extended(path).c_str(), FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
        return false;
    const bool ok = GetFileInformationByHandle(handle, &info) != FALSE;
    CloseHandle(handle);
    return ok;
}
bool Same(const BY_HANDLE_FILE_INFORMATION& a, const BY_HANDLE_FILE_INFORMATION& b)
{
    return a.dwVolumeSerialNumber == b.dwVolumeSerialNumber &&
        a.nFileIndexHigh == b.nFileIndexHigh && a.nFileIndexLow == b.nFileIndexLow;
}
bool Inventory(const std::wstring& path, std::vector<std::wstring> expected)
{
    std::error_code ec;
    std::vector<std::wstring> names;
    for (fs::directory_iterator it(Extended(path), ec), end; !ec && it != end; it.increment(ec))
        names.push_back(it->path().filename().wstring());
    std::sort(names.begin(), names.end());
    std::sort(expected.begin(), expected.end());
    return !ec && names == expected;
}
bool Report(const char* label, bool pass, DWORD error = ERROR_SUCCESS)
{
    std::printf("%s: %s (Win32 %lu)\n", pass ? "PASS" : "FAIL", label, error);
    return pass;
}
struct Temp
{
    std::wstring path;
    ~Temp() { if (!path.empty()) { std::error_code ec; fs::remove_all(Extended(path), ec); } }
};
struct RenameProbe
{
    std::wstring from, to;
    bool attempted = false;
    bool renamed = false;
};
bool Probe(void* context, std::wstring_view, const WIN32_FILE_ATTRIBUTE_DATA&)
{
    auto& p = *static_cast<RenameProbe*>(context);
    if (!p.attempted)
    {
        p.attempted = true;
        p.renamed = MoveFileExW(p.from.c_str(), p.to.c_str(), 0) != FALSE;
        if (p.renamed)
            MoveFileExW(p.to.c_str(), p.from.c_str(), 0);
    }
    return true;
}
bool Exclude(void*, std::wstring_view, const WIN32_FILE_ATTRIBUTE_DATA&) { return false; }
}

int main()
{
    wchar_t temp[MAX_PATH]{}, unique[MAX_PATH]{};
    const DWORD n = GetTempPathW(MAX_PATH, temp);
    if (!n || n >= MAX_PATH || !GetTempFileNameW(temp, L"SDI", 0, unique) ||
        !DeleteFileW(unique) || !CreateDirectoryW(unique, nullptr))
        return Report("private fixture", false, GetLastError()) ? 0 : 1;
    Temp root{unique};
    const auto source = root.path + L"\\source-\u6771\u4EAC";
    const auto base = root.path + L"\\" + std::wstring(120, L'\u6771');
    const auto mid = base + L"\\" + std::wstring(120, L'\u4EAC');
    const auto target = mid + L"\\target-\U0001F600";
    const auto old = mid + L"\\original";
    const auto moved = mid + L"\\attempted-rename";
    const std::wstring leaf = L"\\payload-\U0001F600.txt";
    if (!Dir(source) || !Dir(base) || !Dir(mid) || !Dir(target) ||
        !Payload(source+leaf, 0x81, true) || !Payload(target+L"\\old.txt", 0x17, true) ||
        target.size() <= MAX_PATH)
        return Report("private Unicode long-path target", false, GetLastError()) ? 0 : 1;
    Utf16DiskPath src, parent;
    if (!Own(source, src) || !Own(target, parent)) return 1;
    BY_HANDLE_FILE_INFORMATION original{}, replacement{}, stillOriginal{};
    if (!Identity(target, original) || !MoveFileExW(Extended(target).c_str(), Extended(old).c_str(), 0) ||
        !Dir(target) || !Payload(target+L"\\new.txt", 0xE2, true) ||
        !Identity(target, replacement) || !Identity(old, stillOriginal) ||
        Same(original, replacement) || !Same(original, stillOriginal))
        return Report("distinct real replacement directory identity", false, GetLastError()) ? 0 : 1;
    UnicodeTreeCopyPolicy policy{};
    DWORD error = ERROR_SUCCESS;
    ULONGLONG budget = 1;
    bool published = true;
    const auto copy = [&](const wchar_t* name, const BY_HANDLE_FILE_INFORMATION* expected)
    {
        Utf16DiskPath dest;
        if (!Own(target+L"\\"+name, dest)) return false;
        return CopyUnicodeClipboardTree(src, parent, dest, budget, error, &policy, nullptr,
                                        &published, expected);
    };
    const bool stale = copy(L"stale", &original);
    bool ok = Report("stale target identity rejected before source budget or staging",
        !stale && !published && error == ERROR_FILE_INVALID && budget == 1 &&
        Inventory(target, {L"new.txt"}) && Inventory(old, {L"old.txt"}) &&
        Payload(target+L"\\new.txt", 0xE2, false) && Payload(old+L"\\old.txt", 0x17, false), error);

    if (!Dir(target+L"\\occupied") || !Payload(target+L"\\occupied\\sentinel", 0x41, true) ||
        !Payload(target+L"\\occupied-file", 0x63, true))
        return 1;
    budget = 1;
    published = true;
    const bool dirCollision = copy(L"occupied", &replacement);
    ok &= Report("directory collision before staging", !dirCollision && !published &&
        error == ERROR_ALREADY_EXISTS && Inventory(target, {L"new.txt", L"occupied", L"occupied-file"}) &&
        Inventory(target+L"\\occupied", {L"sentinel"}) &&
        Payload(target+L"\\occupied\\sentinel", 0x41, false), error);
    budget = 1;
    published = true;
    const bool fileCollision = copy(L"occupied-file", &replacement);
    ok &= Report("file collision before staging", !fileCollision && !published &&
        error == ERROR_ALREADY_EXISTS && Inventory(target, {L"new.txt", L"occupied", L"occupied-file"}) &&
        Payload(target+L"\\occupied-file", 0x63, false), error);

    policy.skipEmptyDirectories = true;
    policy.matchesFile = Exclude;
    budget = 0;
    published = true;
    const bool noOp = copy(L"empty", &replacement);
    ok &= Report("fully filtered tree remains a no-op", noOp && !published &&
        error == ERROR_SUCCESS && budget == 0 &&
        Inventory(target, {L"new.txt", L"occupied", L"occupied-file"}), error);

    RenameProbe probe{Extended(target), Extended(moved)};
    policy.skipEmptyDirectories = false;
    policy.context = &probe;
    policy.matchesFile = Probe;
    budget = 1;
    published = false;
    const bool good = copy(L"success", &replacement);
    BY_HANDLE_FILE_INFORMATION after{};
    ok &= Report("parent protected against ordinary rename during source enumeration and copy",
        good && published && probe.attempted && !probe.renamed && budget == 0 &&
        Identity(target, after) && Same(replacement, after) &&
        Inventory(target, {L"new.txt", L"occupied", L"occupied-file", L"success"}) &&
        Inventory(target+L"\\success", {leaf.substr(1)}) &&
        Payload(target+L"\\success"+leaf, 0x81, false), error);
    ok &= Report("independent source and both destination guards unchanged",
        Inventory(source, {leaf.substr(1)}) && Payload(source+leaf, 0x81, false) &&
        Inventory(old, {L"old.txt"}) && Payload(old+L"\\old.txt", 0x17, false) &&
        Payload(target+L"\\new.txt", 0xE2, false) &&
        Payload(target+L"\\occupied\\sentinel", 0x41, false) &&
        Payload(target+L"\\occupied-file", 0x63, false));
    std::error_code ec;
    fs::remove_all(Extended(root.path), ec);
    ok &= Report("fixture cleanup", !ec);
    if (!ec) root.path.clear();
    return ok ? 0 : 1;
}

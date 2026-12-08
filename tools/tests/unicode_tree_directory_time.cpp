// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/win32_unicode_clipboard_files.h"
#include <filesystem>
#include <cstdio>
#include <string>

namespace
{
using namespace Salamander;
namespace fs = std::filesystem;
bool Own(const std::wstring& name, Utf16DiskPath& out)
{
    Utf16PathError error;
    return Utf16DiskPath::TryCreateAbsolute(std::u16string(name.begin(), name.end()), out, error);
}
std::wstring Extended(const std::wstring& path)
{
    std::wstring extended;
    DWORD error = ERROR_SUCCESS;
    if (!TryMakeExtendedLengthPath(path.c_str(), extended, error))
        return {};
    return extended;
}
bool Dir(const std::wstring& name)
{
    return CreateDirectoryW(Extended(name).c_str(), nullptr) != FALSE;
}
bool LastWrite(const std::wstring& path, FILETIME& time, bool set)
{
    const HANDLE file = CreateFileW(Extended(path).c_str(),
        set ? FILE_WRITE_ATTRIBUTES : FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    const bool ok = set ? SetFileTime(file, nullptr, nullptr, &time) != FALSE :
                          GetFileTime(file, nullptr, nullptr, &time) != FALSE;
    CloseHandle(file);
    return ok;
}
bool SameTime(const std::wstring& path, const FILETIME& expected)
{
    FILETIME actual{};
    return LastWrite(path, actual, false) && CompareFileTime(&actual, &expected) == 0;
}
bool Absent(const std::wstring& path)
{
    if (GetFileAttributesW(Extended(path).c_str()) != INVALID_FILE_ATTRIBUTES)
        return false;
    const DWORD error = GetLastError();
    return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND;
}
bool Payload(const std::wstring& path, bool write)
{
    const HANDLE file = CreateFileW(Extended(path).c_str(), write ? GENERIC_WRITE : GENERIC_READ,
        FILE_SHARE_READ, nullptr, write ? CREATE_NEW : OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    const BYTE expected[]{0, 77, 255, 13};
    BYTE actual[5]{};
    DWORD count = 0;
    const bool ok = write ?
        WriteFile(file, expected, static_cast<DWORD>(sizeof(expected)), &count, nullptr) &&
            count == sizeof(expected) :
        ReadFile(file, actual, static_cast<DWORD>(sizeof(actual)), &count, nullptr) &&
            count == sizeof(expected) && std::memcmp(actual, expected, sizeof(expected)) == 0;
    CloseHandle(file);
    return ok;
}
bool Match(void*, std::wstring_view name, const WIN32_FILE_ATTRIBUTE_DATA&)
{
    return name == L"keep-\U0001F600.txt";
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
}
int main()
{
    wchar_t temp[MAX_PATH]{}, unique[MAX_PATH]{};
    const DWORD n = GetTempPathW(MAX_PATH, temp);
    if (!n || n >= MAX_PATH || !GetTempFileNameW(temp, L"SDT", 0, unique) ||
        !DeleteFileW(unique) || !CreateDirectoryW(unique, nullptr))
        return Report("private fixture", false, GetLastError()) ? 0 : 1;
    Temp root{unique};
    const auto source = root.path + L"\\source-\u6771\u4EAC";
    const auto parent = root.path + L"\\target";
    const auto one = L"\\" + std::wstring(120, L'\u6771');
    const auto two = one + L"\\" + std::wstring(120, L'\u4EAC');
    const std::wstring leaf = two + L"\\keep-\U0001F600.txt";
    const std::wstring empty = L"\\empty", filtered = L"\\filtered";
    if (!Dir(source) || !Dir(parent) || !Dir(source+one) || !Dir(source+two) ||
        !Dir(source+empty) || !Dir(source+filtered) || !Payload(source+leaf, true) ||
        !Payload(source+filtered+L"\\excluded.bin", true) ||
        source.size()+leaf.size() <= MAX_PATH)
        return Report("Unicode directory-time fixture", false, GetLastError()) ? 0 : 1;
    const std::wstring relatives[]{L"",one,two,empty,filtered};
    FILETIME times[5]{};
    for (WORD i=0; i<5; ++i)
    {
        SYSTEMTIME date{};
        date.wYear=2004; date.wMonth=5; date.wDay=static_cast<WORD>(i+1);
        date.wHour=10; date.wMinute=20; date.wSecond=30;
        if (!SystemTimeToFileTime(&date, &times[i]) ||
            !LastWrite(source+relatives[i], times[i], true) ||
            !SameTime(source+relatives[i], times[i]))
            return Report("seed distinct directory last-write times", false, GetLastError()) ? 0 : 1;
    }
    Utf16DiskPath s,p;
    if (!Own(source,s) || !Own(parent,p)) return 1;
    DWORD error=0;
    auto copy = [&](const wchar_t* name, const UnicodeTreeCopyPolicy* policy, bool& published)
    {
        Utf16DiskPath target;
        if (!Own(parent+L"\\"+name,target)) return false;
        ULONGLONG budget=8;
        return CopyUnicodeClipboardTree(s,p,target,budget,error,policy,nullptr,&published);
    };
    UnicodeTreeCopyPolicy policy{};
    policy.matchesFile=Match;
    policy.preserveDirectoryTime=true;
    bool published=false;
    const bool kept=copy(L"keep", &policy,published);
    bool ok=Report("preserve option publishes filtered tree",kept && published,error);
    for (std::size_t i=0; i<5; ++i)
        ok &= Report("preserved root/nested/empty directory last-write",
            SameTime(parent+L"\\keep"+relatives[i],times[i]));
    ok &= Report("retained file bytes",Payload(parent+L"\\keep"+leaf,false));
    ok &= Report("excluded file absent",Absent(parent+L"\\keep"+filtered+L"\\excluded.bin"));
    policy.skipEmptyDirectories=true;
    published=false;
    const bool pruned=copy(L"prune", &policy,published);
    ok &= Report("preserve option with SkipEmptyDirs",pruned && published,error);
    for (std::size_t i=0; i<3; ++i)
        ok &= Report("preserved retained ancestor last-write",
            SameTime(parent+L"\\prune"+relatives[i],times[i]));
    ok &= Report("empty directories pruned",Absent(parent+L"\\prune"+empty) &&
        Absent(parent+L"\\prune"+filtered));
    policy.preserveDirectoryTime=false;
    published=false;
    const bool normal=copy(L"normal",&policy,published);
    ok &= Report("option disabled leaves new directory timestamp",
        normal && published && !SameTime(parent+L"\\normal",times[0]) &&
        Payload(parent+L"\\normal"+leaf,false),error);
    published=false;
    const bool clipboard=copy(L"clipboard",nullptr,published);
    ok &= Report("clipboard default unchanged, unfiltered and no timestamp option",
        clipboard && published && !SameTime(parent+L"\\clipboard",times[0]) &&
        Payload(parent+L"\\clipboard"+filtered+L"\\excluded.bin",false),error);
    policy.preserveDirectoryTime=true;
    published=true;
    const bool collision=copy(L"keep",&policy,published);
    ok &= Report("existing tree never overwritten",!collision && !published &&
        SameTime(parent+L"\\keep",times[0]) && Payload(parent+L"\\keep"+leaf,false),error);
    for (std::size_t i=0; i<5; ++i)
        ok &= Report("source directory time unchanged",SameTime(source+relatives[i],times[i]));
    ok &= Report("source contents unchanged",Payload(source+leaf,false) &&
        Payload(source+filtered+L"\\excluded.bin",false));
    std::error_code ec;
    fs::remove_all(Extended(root.path),ec);
    ok &= Report("fixture cleanup",!ec);
    if (!ec) root.path.clear();
    return ok ? 0 : 1;
}

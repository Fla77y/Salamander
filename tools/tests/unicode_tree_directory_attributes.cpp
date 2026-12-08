// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/win32_unicode_clipboard_files.h"
#include <filesystem>
#include <cstdio>

namespace
{
using namespace Salamander;
namespace fs = std::filesystem;
constexpr DWORD mask = FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_ARCHIVE;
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
bool HasFlags(const std::wstring& path, DWORD flags)
{
    const DWORD actual = GetFileAttributesW(Extended(path).c_str());
    return actual != INVALID_FILE_ATTRIBUTES && (actual & FILE_ATTRIBUTE_DIRECTORY) &&
        (actual & mask) == flags;
}
bool SeedFlags(const std::wstring& path, DWORD flags)
{
    return SetFileAttributesW(Extended(path).c_str(), flags ? flags : FILE_ATTRIBUTE_NORMAL) &&
        HasFlags(path, flags);
}
bool Dir(const std::wstring& path)
{
    return CreateDirectoryW(Extended(path).c_str(), nullptr) != FALSE;
}
bool Payload(const std::wstring& path, bool write)
{
    const HANDLE file = CreateFileW(Extended(path).c_str(), write ? GENERIC_WRITE : GENERIC_READ,
        FILE_SHARE_READ, nullptr, write ? CREATE_NEW : OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    const BYTE expected[]{0, 0x81, 0xff, 0x17};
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
    if (!n || n >= MAX_PATH || !GetTempFileNameW(temp, L"SDA", 0, unique) ||
        !DeleteFileW(unique) || !CreateDirectoryW(unique, nullptr))
        return Report("private fixture", false, GetLastError()) ? 0 : 1;
    Temp root{unique};
    const auto source = root.path + L"\\source-\u6771\u4EAC";
    const auto parent = root.path + L"\\target";
    const auto one = L"\\" + std::wstring(120, L'\u6771');
    const auto two = one + L"\\" + std::wstring(120, L'\u4EAC');
    const auto leaf = two + L"\\payload-\U0001F600.txt";
    const std::wstring empty = L"\\empty";
    if (!Dir(source) || !Dir(parent) || !Dir(source+one) || !Dir(source+two) ||
        !Dir(source+empty) || !Payload(source+leaf, true) || source.size()+leaf.size() <= MAX_PATH)
        return Report("Unicode long-path fixture", false, GetLastError()) ? 0 : 1;
    const std::wstring relative[]{L"",one,two,empty};
    const DWORD expected[]{FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_ARCHIVE, FILE_ATTRIBUTE_SYSTEM,
        0, FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM};
    for (std::size_t i=0; i<4; ++i)
        if (!SeedFlags(source+relative[i], expected[i]))
            return Report("seed independent directory flags", false, GetLastError()) ? 0 : 1;

    Utf16DiskPath s,p;
    if (!Own(source,s) || !Own(parent,p)) return 1;
    DWORD error=ERROR_SUCCESS;
    auto copy = [&](const wchar_t* name, const UnicodeTreeCopyPolicy* policy, bool& published)
    {
        Utf16DiskPath target;
        if (!Own(parent+L"\\"+name,target)) return false;
        ULONGLONG budget=4;
        return CopyUnicodeClipboardTree(s,p,target,budget,error,policy,nullptr,&published);
    };
    UnicodeTreeCopyPolicy policy{};
    policy.copyBasicDirectoryAttributes=true;
    bool published=false;
    const bool copied=copy(L"attributes",&policy,published);
    bool ok=Report("F5 policy publishes complete tree",copied && published,error);
    for (std::size_t i=0; i<4; ++i)
        ok &= Report("exact root/nested/empty directory flags",
            HasFlags(parent+L"\\attributes"+relative[i],expected[i]));
    ok &= Report("published bytes",Payload(parent+L"\\attributes"+leaf,false));

    published=false;
    const bool clipboard=copy(L"clipboard",nullptr,published);
    const DWORD clipboardRoot=GetFileAttributesW(Extended(parent+L"\\clipboard").c_str());
    const DWORD clipboardChild=GetFileAttributesW(Extended(parent+L"\\clipboard"+one).c_str());
    ok &= Report("clipboard default does not acquire source hidden/system bits",
        clipboard && published && clipboardRoot != INVALID_FILE_ATTRIBUTES &&
        clipboardChild != INVALID_FILE_ATTRIBUTES &&
        !(clipboardRoot & FILE_ATTRIBUTE_HIDDEN) && !(clipboardChild & FILE_ATTRIBUTE_SYSTEM) &&
        Payload(parent+L"\\clipboard"+leaf,false),error);

    published=true;
    const bool collision=copy(L"attributes",&policy,published);
    ok &= Report("existing tree never overwritten",!collision && !published &&
        HasFlags(parent+L"\\attributes",expected[0]) &&
        Payload(parent+L"\\attributes"+leaf,false),error);
    for (std::size_t i=0; i<4; ++i)
        ok &= Report("source flags unchanged",HasFlags(source+relative[i],expected[i]));
    ok &= Report("source bytes unchanged",Payload(source+leaf,false));

    std::error_code ec;
    fs::remove_all(Extended(root.path),ec);
    ok &= Report("fixture cleanup",!ec);
    if (!ec) root.path.clear();
    return ok ? 0 : 1;
}

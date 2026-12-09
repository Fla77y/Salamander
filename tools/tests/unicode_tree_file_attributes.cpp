// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/win32_unicode_clipboard_files.h"
#include <filesystem>
#include <cstdio>

namespace
{
using namespace Salamander;
namespace fs = std::filesystem;
constexpr DWORD mask = FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM |
    FILE_ATTRIBUTE_ARCHIVE | FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_NOT_CONTENT_INDEXED;
std::wstring Extended(const std::wstring& path)
{
    std::wstring result;
    DWORD error = ERROR_SUCCESS;
    return TryMakeExtendedLengthPath(path.c_str(), result, error) ? result : std::wstring{};
}
bool Own(const std::wstring& path, Utf16DiskPath& out)
{
    Utf16PathError error;
    return Utf16DiskPath::TryCreateAbsolute(std::u16string(path.begin(), path.end()), out, error);
}
bool HasFlags(const std::wstring& path, DWORD flags)
{
    const DWORD actual = GetFileAttributesW(Extended(path).c_str());
    const DWORD error = actual == INVALID_FILE_ATTRIBUTES ? GetLastError() : ERROR_SUCCESS;
    const bool matches = actual != INVALID_FILE_ATTRIBUTES && !(actual & FILE_ATTRIBUTE_DIRECTORY) &&
        (actual & mask) == flags;
    if (!matches)
        std::printf("  expected flags 0x%08lX; actual 0x%08lX; mask 0x%08lX (Win32 %lu)\n",
            flags, actual, mask, error);
    return matches;
}
bool Payload(const std::wstring& path, BYTE seed, bool write)
{
    const HANDLE file = CreateFileW(Extended(path).c_str(), write ? GENERIC_WRITE : GENERIC_READ,
        FILE_SHARE_READ, nullptr, write ? CREATE_NEW : OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    const BYTE expected[]{seed, 0, 0xff, 0x17};
    BYTE actual[5]{};
    DWORD count = 0;
    const bool ok = write ?
        WriteFile(file, expected, sizeof(expected), &count, nullptr) && count == sizeof(expected) :
        ReadFile(file, actual, sizeof(actual), &count, nullptr) &&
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
    bool Cleanup()
    {
        if (path.empty()) return true;
        std::error_code ec;
        bool ok = true;
        for (fs::recursive_directory_iterator it(Extended(path), ec), end; !ec && it != end; it.increment(ec))
            if (!SetFileAttributesW(it->path().c_str(), FILE_ATTRIBUTE_NORMAL)) ok = false;
        ok = ok && !ec;
        ec.clear();
        fs::remove_all(Extended(path), ec);
        if (!ec) path.clear();
        return ok && !ec;
    }
    ~Temp() { Cleanup(); }
};
}
int main()
{
    wchar_t temp[MAX_PATH]{}, unique[MAX_PATH]{};
    const DWORD n = GetTempPathW(MAX_PATH, temp);
    if (!n || n >= MAX_PATH || !GetTempFileNameW(temp, L"SFA", 0, unique) ||
        !DeleteFileW(unique) || !CreateDirectoryW(unique, nullptr)) return 1;
    Temp root{unique};
    const auto source = root.path + L"\\source-\u6771\u4EAC";
    const auto parent = root.path + L"\\target";
    const auto one = L"\\" + std::wstring(120, L'\u6771');
    const auto two = one + L"\\" + std::wstring(120, L'\u4EAC');
    const std::wstring leaf[]{L"\\plain.txt", two + L"\\payload-\U0001F600.txt"};
    for (const auto& dir : {source, parent, source+one, source+two})
        if (!CreateDirectoryW(Extended(dir).c_str(), nullptr)) return 1;
    const DWORD flags[]{FILE_ATTRIBUTE_ARCHIVE, FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM |
        FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_NOT_CONTENT_INDEXED};
    const BYTE seeds[]{0x12, 0x81};
    for (int i=0; i<2; ++i)
        if (!Payload(source+leaf[i], seeds[i], true) ||
            !SetFileAttributesW(Extended(source+leaf[i]).c_str(), flags[i]) ||
            !HasFlags(source+leaf[i], flags[i])) return 1;
    if (source.size()+leaf[1].size() <= MAX_PATH) return 1;
    Utf16DiskPath s,p;
    if (!Own(source,s) || !Own(parent,p)) return 1;
    UnicodeTreeCopyPolicy policy{};
    policy.copyBasicFileAttributes = true;
    DWORD error = ERROR_SUCCESS;
    auto copy = [&](const wchar_t* name, bool& published)
    {
        Utf16DiskPath target;
        if (!Own(parent+L"\\"+name,target)) return false;
        ULONGLONG budget = 8;
        return CopyUnicodeClipboardTree(s,p,target,budget,error,&policy,nullptr,&published);
    };
    bool ok = true;
    // Exercise CopyAttrs with and without retention for stream verification.
    // The existing three modes retain exactly their original expectations.
    for (int mode=0; mode<5; ++mode)
    {
        policy.preserveFileArchive = mode != 0;
        policy.clearReadOnly = mode == 2 || mode == 4;
        policy.preserveNamedStreams = mode >= 3;
        const wchar_t* names[]{L"default", L"preserve", L"optical", L"preserve-streams", L"optical-streams"};
        const wchar_t* name = names[mode];
        std::printf("Copy mode %d: preserveArchive=%d, clearReadOnly=%d, preserveStreams=%d\n",
            mode, policy.preserveFileArchive, policy.clearReadOnly, policy.preserveNamedStreams);
        bool published = false;
        const bool copied = copy(name,published);
        ok &= Report("publish recursive copy",copied && published,error);
        for (int i=0; i<2; ++i)
        {
            DWORD desired = mode == 0 ? flags[i] | FILE_ATTRIBUTE_ARCHIVE : flags[i];
            if (mode == 2 || mode == 4) desired &= ~FILE_ATTRIBUTE_READONLY;
            const auto target = parent+L"\\"+name+leaf[i];
            ok &= Report("exact copied file attributes",HasFlags(target,desired));
            ok &= Report("exact copied bytes",Payload(target,seeds[i],false));
            ok &= Report("source attributes and bytes unchanged",HasFlags(source+leaf[i],flags[i]) &&
                Payload(source+leaf[i],seeds[i],false));
        }
    }
    // Keep the original collision case on the original final policy.
    policy.preserveNamedStreams = false;
    bool published = true;
    const bool collision = copy(L"default",published);
    ok &= Report("existing target tree refused",!collision && !published,error);
    for (int i=0; i<2; ++i)
        ok &= Report("collision preserves existing target flags and bytes",
            HasFlags(parent+L"\\default"+leaf[i],flags[i] | FILE_ATTRIBUTE_ARCHIVE) &&
            Payload(parent+L"\\default"+leaf[i],seeds[i],false));
    ok &= Report("fixture cleanup",root.Cleanup());
    return ok ? 0 : 1;
}

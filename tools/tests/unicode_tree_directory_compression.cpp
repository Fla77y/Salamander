// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/win32_unicode_clipboard_files.h"
#include <filesystem>
#include <cstdio>

namespace
{
using namespace Salamander;
namespace fs = std::filesystem;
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
bool HasCompression(const std::wstring& path, bool compressed)
{
    const DWORD actual = GetFileAttributesW(Extended(path).c_str());
    return actual != INVALID_FILE_ATTRIBUTES && (actual & FILE_ATTRIBUTE_DIRECTORY) &&
        (((actual & FILE_ATTRIBUTE_COMPRESSED) != 0) == compressed);
}
bool SetCompression(const std::wstring& path, bool compressed)
{
    const HANDLE dir = CreateFileW(Extended(path).c_str(), GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (dir == INVALID_HANDLE_VALUE) return false;
    USHORT format = compressed ? COMPRESSION_FORMAT_DEFAULT : COMPRESSION_FORMAT_NONE;
    DWORD returned = 0;
    const bool ok = DeviceIoControl(dir, FSCTL_SET_COMPRESSION, &format, sizeof(format),
        nullptr, 0, &returned, nullptr) != FALSE;
    CloseHandle(dir);
    return ok && HasCompression(path, compressed);
}
bool Payload(const std::wstring& path, bool write)
{
    const HANDLE file = CreateFileW(Extended(path).c_str(), write ? GENERIC_WRITE : GENERIC_READ,
        FILE_SHARE_READ, nullptr, write ? CREATE_NEW : OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    const BYTE expected[]{0x81, 0, 0xff, 0x17};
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
        fs::remove_all(Extended(path), ec);
        if (!ec) path.clear();
        return !ec;
    }
    ~Temp() { Cleanup(); }
};
}
int main()
{
    wchar_t temp[MAX_PATH]{}, unique[MAX_PATH]{}, volume[MAX_PATH]{};
    const DWORD n = GetTempPathW(MAX_PATH, temp);
    if (!n || n >= MAX_PATH || !GetVolumePathNameW(temp, volume, MAX_PATH)) return 1;
    DWORD flags = 0;
    if (!GetVolumeInformationW(volume, nullptr, 0, nullptr, nullptr, &flags, nullptr, 0)) return 1;
    if (!(flags & FILE_FILE_COMPRESSION))
    {
        std::puts("SKIP: temporary volume does not support per-file NTFS compression");
        return 0;
    }
    if (!GetTempFileNameW(temp, L"SDC", 0, unique) ||
        !DeleteFileW(unique) || !CreateDirectoryW(unique, nullptr)) return 1;
    Temp root{unique};
    const auto source = root.path + L"\\source-\u6771\u4EAC";
    const auto parent = root.path + L"\\target";
    const auto first = L"\\" + std::wstring(120, L'\u6771');
    const auto second = first + L"\\" + std::wstring(120, L'\u4EAC');
    const std::wstring dirs[]{L"", first, second, L"\\empty"};
    const bool sourceCompression[]{true, false, true, false};
    for (int i = 0; i < 4; ++i)
        if (!CreateDirectoryW(Extended(source + dirs[i]).c_str(), nullptr) ||
            !SetCompression(source + dirs[i], sourceCompression[i])) return 1;
    if (!CreateDirectoryW(Extended(parent).c_str(), nullptr) || !SetCompression(parent, false)) return 1;
    const auto file = second + L"\\payload-\U0001F600.txt";
    if (source.size() + file.size() <= MAX_PATH || !Payload(source + file, true)) return 1;
    Utf16DiskPath s,p;
    if (!Own(source,s) || !Own(parent,p)) return 1;
    UnicodeTreeCopyPolicy policy{};
    DWORD error = ERROR_SUCCESS;
    auto copy = [&](const wchar_t* name, bool& published)
    {
        Utf16DiskPath target;
        if (!Own(parent + L"\\" + name,target)) return false;
        ULONGLONG budget = 4;
        return CopyUnicodeClipboardTree(s,p,target,budget,error,&policy,nullptr,&published);
    };
    bool ok = true;
    for (int mode = 0; mode < 3; ++mode)
    {
        policy.preserveDirectoryCompression = mode == 1;
        const bool inherit = mode == 2;
        if (!SetCompression(parent, inherit)) return 1;
        const wchar_t* name = mode == 0 ? L"default" : mode == 1 ? L"preserve" : L"inherit";
        bool published = false;
        const bool copied = copy(name,published);
        ok &= Report("publish recursive copy", copied && published, error);
        const auto target = parent + L"\\" + name;
        for (int i = 0; i < 4; ++i)
        {
            ok &= Report("exact directory compression", HasCompression(target + dirs[i],
                mode == 1 ? sourceCompression[i] : inherit));
            ok &= Report("source compression unchanged", HasCompression(source + dirs[i], sourceCompression[i]));
        }
        ok &= Report("source and target bytes", Payload(source + file,false) && Payload(target + file,false));
    }
    policy.preserveDirectoryCompression = true;
    bool published = true;
    const bool collision = copy(L"preserve",published);
    ok &= Report("existing tree refused", !collision && !published, error);
    for (int i = 0; i < 4; ++i)
        ok &= Report("collision preserves existing directory flags",
            HasCompression(parent + L"\\preserve" + dirs[i], sourceCompression[i]));
    ok &= Report("collision preserves bytes", Payload(parent + L"\\preserve" + file,false));
    ok &= Report("fixture cleanup", root.Cleanup());
    return ok ? 0 : 1;
}

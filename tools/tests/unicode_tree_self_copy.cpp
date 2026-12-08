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
    return TryMakeExtendedLengthPath(path.c_str(), result, error) ? result : std::wstring{};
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
bool Payload(const std::wstring& path, bool write)
{
    const HANDLE file = CreateFileW(Extended(path).c_str(), write ? GENERIC_WRITE : GENERIC_READ,
        FILE_SHARE_READ, nullptr, write ? CREATE_NEW : OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    const BYTE expected[]{0x81, 0, 0xfe, 0x17};
    BYTE actual[5]{};
    DWORD count = 0;
    const bool ok = write ?
        WriteFile(file, expected, sizeof(expected), &count, nullptr) && count == sizeof(expected) :
        ReadFile(file, actual, sizeof(actual), &count, nullptr) && count == sizeof(expected) &&
            std::memcmp(expected, actual, sizeof(expected)) == 0;
    CloseHandle(file);
    return ok;
}
bool Identity(const std::wstring& path, BY_HANDLE_FILE_INFORMATION& info)
{
    const HANDLE file = CreateFileW(Extended(path).c_str(), FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    const bool ok = GetFileInformationByHandle(file, &info) != FALSE;
    CloseHandle(file);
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
    std::vector<std::wstring> actual;
    for (fs::directory_iterator it(Extended(path), ec), end; !ec && it != end; it.increment(ec))
        actual.push_back(it->path().filename().wstring());
    std::sort(expected.begin(), expected.end());
    std::sort(actual.begin(), actual.end());
    return !ec && actual == expected;
}
// A local directory junction needs no SeCreateSymbolicLinkPrivilege.
// The substitute name is a native DOS-device path, not a Win32 alias.
bool Junction(const std::wstring& link, const std::wstring& target)
{
    const std::wstring substitute = L"\\??\\" + target;
    struct MountPoint
    {
        DWORD tag;
        USHORT length, reserved;
        USHORT substituteOffset, substituteLength, printOffset, printLength;
        wchar_t paths[1024];
    } data{};
    if (substitute.size() + target.size() + 2 > _countof(data.paths)) return false;
    data.tag = IO_REPARSE_TAG_MOUNT_POINT;
    data.substituteLength = static_cast<USHORT>(substitute.size() * sizeof(wchar_t));
    data.printOffset = static_cast<USHORT>((substitute.size() + 1) * sizeof(wchar_t));
    data.printLength = static_cast<USHORT>(target.size() * sizeof(wchar_t));
    data.length = static_cast<USHORT>(8 + (substitute.size() + target.size() + 2) * sizeof(wchar_t));
    std::copy(substitute.begin(), substitute.end(), data.paths);
    std::copy(target.begin(), target.end(), data.paths + substitute.size() + 1);
    if (!Dir(link)) return false;
    const HANDLE file = CreateFileW(Extended(link).c_str(), GENERIC_WRITE, 0, nullptr,
        OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD returned = 0;
    const bool ok = DeviceIoControl(file, FSCTL_SET_REPARSE_POINT, &data,
        static_cast<DWORD>(8 + data.length), nullptr, 0, &returned, nullptr) != FALSE;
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
    std::wstring path, junction;
    bool Cleanup()
    {
        if (path.empty()) return true;
        if (!junction.empty())
        {
            const auto link = Extended(junction);
            if (GetFileAttributesW(link.c_str()) != INVALID_FILE_ATTRIBUTES &&
                !RemoveDirectoryW(link.c_str())) return false;
            junction.clear();
        }
        std::error_code ec;
        fs::remove_all(Extended(path), ec);
        if (!ec) path.clear();
        return !ec;
    }
    ~Temp() { Cleanup(); }
};
bool Exclude(void*, std::wstring_view, const WIN32_FILE_ATTRIBUTE_DATA&) { return false; }
}

int main()
{
    wchar_t temp[MAX_PATH]{}, unique[MAX_PATH]{}, volume[MAX_PATH]{};
    const DWORD n = GetTempPathW(MAX_PATH, temp);
    if (!n || n >= MAX_PATH || !GetVolumePathNameW(temp, volume, MAX_PATH) ||
        !GetTempFileNameW(temp, L"SST", 0, unique) ||
        !DeleteFileW(unique) || !CreateDirectoryW(unique, nullptr)) return 1;
    Temp root{unique, {}};
    const auto source = root.path + L"\\source-\u6771\u4EAC";
    const auto first = std::wstring(120, L'\u6771');
    const auto second = std::wstring(120, L'\u4EAC');
    const auto relative = L"\\" + first + L"\\" + second;
    const auto child = source + relative;
    const auto leaf = std::wstring(L"\\payload-\U0001F600.txt");
    const auto outside = root.path + L"\\outside";
    if (!Dir(source) || !Dir(source+L"\\"+first) || !Dir(child) ||
        !Dir(outside) || !Payload(child+leaf, true) || child.size() <= MAX_PATH) return 1;
    Utf16DiskPath src;
    if (!Own(source, src)) return 1;
    UnicodeTreeCopyPolicy policy{};
    DWORD error = ERROR_SUCCESS;
    bool published = false;
    ULONGLONG budget = 4;
    const auto copy = [&](const std::wstring& parent)
    {
        Utf16DiskPath targetParent, destination;
        BY_HANDLE_FILE_INFORMATION expected{};
        if (!Own(parent, targetParent) || !Own(parent+L"\\copy", destination) ||
            !Identity(parent, expected)) return false;
        budget = 4;
        published = true;
        return CopyUnicodeClipboardTree(src, targetParent, destination, budget, error,
                                        &policy, nullptr, &published, &expected);
    };
    const auto unchanged = [&]()
    {
        return Inventory(source, {first}) && Inventory(source+L"\\"+first, {second}) &&
            Inventory(child, {leaf.substr(1)}) && Payload(child+leaf, false);
    };
    bool ok = true;
    for (const auto& target : {source, child})
    {
        const bool copied = copy(target);
        ok &= Report("direct self/descendant copy refused without staging",
            !copied && !published && error == ERROR_INVALID_PARAMETER && unchanged(), error);
    }

    DWORD flags = 0;
    if (!GetVolumeInformationW(volume, nullptr, 0, nullptr, nullptr, &flags, nullptr, 0))
        return 1;
    if ((flags & FILE_SUPPORTS_REPARSE_POINTS) && root.path.size() >= 3 && root.path[1] == L':')
    {
        root.junction = root.path + L"\\alias";
        if (!Junction(root.junction, source)) return 1;
        const auto aliasChild = root.junction + relative;
        BY_HANDLE_FILE_INFORMATION original{}, alias{};
        if (!Identity(child, original) || !Identity(aliasChild, alias) || !Same(original, alias) ||
            (alias.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) return 1;
        const bool copied = copy(aliasChild);
        ok &= Report("junction ancestor alias refused by directory identity before staging",
            !copied && !published && error == ERROR_INVALID_PARAMETER && unchanged(), error);
        // A completely filtered operation must still be a successful no-op.
        policy.skipEmptyDirectories = true;
        policy.matchesFile = Exclude;
        const bool noOp = copy(aliasChild);
        ok &= Report("fully filtered alias is a no-op",
            noOp && !published && error == ERROR_SUCCESS && budget == 4 && unchanged(), error);
        policy = {};
    }
    else
        std::puts("SKIP: temporary volume lacks local junction fixture support");

    const bool copied = copy(outside);
    ok &= Report("unrelated directory still receives exact tree",
        copied && published && budget == 0 && unchanged() &&
        Inventory(outside, {L"copy"}) && Inventory(outside+L"\\copy", {first}) &&
        Inventory(outside+L"\\copy\\"+first, {second}) &&
        Inventory(outside+L"\\copy"+relative, {leaf.substr(1)}) &&
        Payload(outside+L"\\copy"+relative+leaf, false), error);
    ok &= Report("fixture cleanup", root.Cleanup());
    return ok ? 0 : 1;
}

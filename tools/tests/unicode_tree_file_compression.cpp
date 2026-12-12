// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/win32_unicode_clipboard_files.h"
#include <filesystem>
#include <cstdio>

namespace
{
using namespace Salamander;
namespace fs = std::filesystem;
constexpr wchar_t stream[] = L":metadata-\u6771\U0001F600";
constexpr FILETIME stamp{0x9E3D4000, 0x01D5C119};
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
bool HasFlags(const std::wstring& path, bool compressed, bool readOnly)
{
    const DWORD actual = GetFileAttributesW(Extended(path).c_str());
    return actual != INVALID_FILE_ATTRIBUTES && !(actual & FILE_ATTRIBUTE_DIRECTORY) &&
        (((actual & FILE_ATTRIBUTE_COMPRESSED) != 0) == compressed) &&
        (((actual & FILE_ATTRIBUTE_READONLY) != 0) == readOnly);
}
bool SetCompression(const std::wstring& path, bool compressed)
{
    const HANDLE file = CreateFileW(Extended(path).c_str(), GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    USHORT format = compressed ? COMPRESSION_FORMAT_DEFAULT : COMPRESSION_FORMAT_NONE;
    DWORD returned = 0;
    const bool ok = DeviceIoControl(file, FSCTL_SET_COMPRESSION, &format, sizeof(format),
        nullptr, 0, &returned, nullptr) != FALSE;
    CloseHandle(file);
    const DWORD actual = GetFileAttributesW(Extended(path).c_str());
    return ok && actual != INVALID_FILE_ATTRIBUTES &&
        (((actual & FILE_ATTRIBUTE_COMPRESSED) != 0) == compressed);
}
bool Payload(const std::wstring& extended, BYTE seed, bool write, bool alternateStream = false)
{
    const DWORD disposition = write ? (alternateStream ? OPEN_ALWAYS : CREATE_NEW) : OPEN_EXISTING;
    SetLastError(ERROR_SUCCESS);
    const HANDLE file = CreateFileW(extended.c_str(), write ? GENERIC_WRITE : GENERIC_READ,
        FILE_SHARE_READ, nullptr, disposition, FILE_ATTRIBUTE_NORMAL, nullptr);
    const DWORD openError = GetLastError();
    if (file == INVALID_HANDLE_VALUE) return false;
    // An ADS uses an existing base file. Only write a newly created stream.
    if (write && alternateStream && openError != ERROR_SUCCESS)
    {
        CloseHandle(file);
        return false;
    }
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
bool CheckStamp(const std::wstring& path, bool write)
{
    const HANDLE file = CreateFileW(Extended(path).c_str(), write ? FILE_WRITE_ATTRIBUTES : FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    FILETIME actual{};
    const bool ok = write ? SetFileTime(file, nullptr, nullptr, &stamp) != FALSE :
        GetFileTime(file, nullptr, nullptr, &actual) && CompareFileTime(&actual, &stamp) == 0;
    CloseHandle(file);
    return ok;
}
bool VerifyStreams(const std::wstring& path, BYTE seed)
{
    const auto extended = Extended(path);
    WIN32_FIND_STREAM_DATA data{};
    const HANDLE find = FindFirstStreamW(extended.c_str(), FindStreamInfoStandard, &data, 0);
    if (find == INVALID_HANDLE_VALUE) return false;
    int primary = 0, named = 0;
    bool ok = true;
    const std::wstring expected = std::wstring(stream) + L":$DATA";
    do
    {
        if (wcscmp(data.cStreamName, L"::$DATA") == 0 && data.StreamSize.QuadPart == 4) ++primary;
        else if (data.cStreamName == expected && data.StreamSize.QuadPart == 4) ++named;
        else ok = false;
    } while (FindNextStreamW(find, &data));
    ok = ok && GetLastError() == ERROR_HANDLE_EOF;
    FindClose(find);
    return ok && primary == 1 && named == 1 && Payload(extended, seed, false) &&
        Payload(extended + stream, static_cast<BYTE>(seed ^ 0x55), false);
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
    wchar_t temp[MAX_PATH]{}, unique[MAX_PATH]{}, volume[MAX_PATH]{};
    const DWORD n = GetTempPathW(MAX_PATH, temp);
    if (!n || n >= MAX_PATH || !GetVolumePathNameW(temp, volume, MAX_PATH)) return 1;
    DWORD flags = 0;
    if (!GetVolumeInformationW(volume, nullptr, 0, nullptr, nullptr, &flags, nullptr, 0)) return 1;
    if ((flags & (FILE_FILE_COMPRESSION | FILE_NAMED_STREAMS)) != (FILE_FILE_COMPRESSION | FILE_NAMED_STREAMS))
    {
        std::puts("SKIP: temporary volume lacks compression or named streams");
        return 0;
    }
    if (!GetTempFileNameW(temp, L"SFC", 0, unique) ||
        !DeleteFileW(unique) || !CreateDirectoryW(unique, nullptr)) return 1;
    Temp root{unique};
    const auto source = root.path + L"\\source-\u6771\u4EAC";
    const auto parent = root.path + L"\\target";
    const auto first = L"\\" + std::wstring(120, L'\u6771');
    const auto second = first + L"\\" + std::wstring(120, L'\u4EAC');
    for (const auto& dir : {source, parent, source + first, source + second})
        if (!CreateDirectoryW(Extended(dir).c_str(), nullptr) || !SetCompression(dir, false)) return 1;
    const std::wstring files[]{second + L"\\compressed-\U0001F600.txt", second + L"\\plain-\u6771.txt",
        second + L"\\writable-\u4EAC.txt"};
    const bool compressed[]{true, false, true};
    const bool readOnly[]{true, true, false};
    const BYTE seeds[]{0x12, 0x81, 0x47};
    for (int i = 0; i < 3; ++i)
    {
        const auto path = source + files[i];
        if (path.size() <= MAX_PATH || !Payload(Extended(path), seeds[i], true) ||
            !Payload(Extended(path) + stream, static_cast<BYTE>(seeds[i] ^ 0x55), true, true) ||
            !SetCompression(path, compressed[i]) || !CheckStamp(path, true) ||
            (readOnly[i] && !SetFileAttributesW(Extended(path).c_str(), FILE_ATTRIBUTE_READONLY)) ||
            !HasFlags(path, compressed[i], readOnly[i]) || !VerifyStreams(path,seeds[i])) return 1;
    }
    Utf16DiskPath s,p;
    if (!Own(source,s) || !Own(parent,p)) return 1;
    UnicodeTreeCopyPolicy policy{};
    policy.copyFileCompression = true;
    policy.copyBasicFileAttributes = true;
    policy.preserveNamedStreams = true;
    DWORD error = ERROR_SUCCESS;
    auto copy = [&](const wchar_t* name, bool& published)
    {
        Utf16DiskPath target;
        if (!Own(parent + L"\\" + name,target)) return false;
        ULONGLONG budget = 24;
        return CopyUnicodeClipboardTree(s,p,target,budget,error,&policy,nullptr,&published) && budget == 0;
    };
    bool ok = true;
    const wchar_t* names[]{L"default-plain", L"preserve-plain", L"default-compressed", L"preserve-compressed"};
    for (int mode = 0; mode < 4; ++mode)
    {
        const bool inherit = mode >= 2;
        policy.preserveFileCompression = (mode & 1) != 0;
        if (!SetCompression(parent, inherit)) return 1;
        bool published = false;
        const bool copied = copy(names[mode],published);
        ok &= Report("publish recursive copy and exact ADS budget", copied && published, error);
        const auto target = parent + L"\\" + names[mode];
        for (int i = 0; i < 3; ++i)
        {
            ok &= Report("exact compression and readonly", HasFlags(target + files[i],
                policy.preserveFileCompression ? compressed[i] : inherit, readOnly[i]));
            ok &= Report("exact copied streams and last write", VerifyStreams(target + files[i],seeds[i]) &&
                CheckStamp(target + files[i],false));
            ok &= Report("source flags, streams and timestamp unchanged",
                HasFlags(source + files[i],compressed[i],readOnly[i]) &&
                VerifyStreams(source + files[i],seeds[i]) && CheckStamp(source + files[i],false));
        }
    }
    policy.preserveFileCompression = true;
    bool published = true;
    const bool collision = copy(names[1],published);
    ok &= Report("existing tree refused", !collision && !published, error);
    for (int i = 0; i < 3; ++i)
        ok &= Report("collision preserves existing file flags and bytes",
            HasFlags(parent + L"\\" + names[1] + files[i],compressed[i],readOnly[i]) &&
            VerifyStreams(parent + L"\\" + names[1] + files[i],seeds[i]));

    // Direct helper contract: the optional extra lock must not weaken the
    // retained publication's protection against third-party writes/deletes.
    Utf16DiskPath from,to;
    if (!Own(source + files[2],from) || !Own(parent + L"\\locked.txt",to)) return 1;
    BY_HANDLE_FILE_INFORMATION identity{};
    if (!TryReadUnicodeRegularFileIdentity(from,identity,error)) return 1;
    HANDLE retained = INVALID_HANDLE_VALUE, extra = INVALID_HANDLE_VALUE;
    UnicodeFileOperationsDetail::CopyCompressionPolicy invalid{true,nullptr};
    const bool refused = TryCopyUnicodeFileNoOverwrite(from,to,error,&identity,&retained,false,false,0,0,&invalid);
    ok &= Report("missing companion guard rejected before publication", !refused &&
        error == ERROR_INVALID_PARAMETER && retained == INVALID_HANDLE_VALUE &&
        GetFileAttributesW(Extended(parent + L"\\locked.txt").c_str()) == INVALID_FILE_ATTRIBUTES,error);
    UnicodeFileOperationsDetail::CopyCompressionPolicy requested{false,&extra};
    const bool copied = TryCopyUnicodeFileNoOverwrite(from,to,error,&identity,&retained,false,false,0,0,&requested);
    ok &= Report("retained verified publication", copied && retained != INVALID_HANDLE_VALUE,error);
    if (copied)
    {
        for (DWORD access : {static_cast<DWORD>(GENERIC_WRITE), static_cast<DWORD>(DELETE)})
        {
            const HANDLE other = CreateFileW(Extended(parent + L"\\locked.txt").c_str(),access,
                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,nullptr,
                OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
            ok &= Report("third-party mutation access denied", other == INVALID_HANDLE_VALUE &&
                GetLastError() == ERROR_SHARING_VIOLATION);
            if (other != INVALID_HANDLE_VALUE) CloseHandle(other);
        }
    }
    if (extra != INVALID_HANDLE_VALUE) CloseHandle(extra);
    if (retained != INVALID_HANDLE_VALUE) CloseHandle(retained);
    ok &= Report("retained file exact contents and compression",
        HasFlags(parent + L"\\locked.txt",false,false) && VerifyStreams(parent + L"\\locked.txt",seeds[2]));
    ok &= Report("fixture cleanup", root.Cleanup());
    return ok ? 0 : 1;
}

// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/win32_unicode_clipboard_files.h"
#include <filesystem>
#include <cstdio>
#include <map>
#include <string>

namespace
{
using namespace Salamander;
namespace fs = std::filesystem;
using Streams = std::map<std::wstring, std::string>;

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
bool Write(const std::wstring& path, const std::string& bytes, bool named)
{
    SetLastError(ERROR_SUCCESS);
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0,
        nullptr, named ? OPEN_ALWAYS : CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    const DWORD openError = GetLastError();
    if (file == INVALID_HANDLE_VALUE)
        return false;
    DWORD count = 0;
    const bool ok = (!named || openError == ERROR_SUCCESS) &&
        WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &count, nullptr) &&
        count == bytes.size();
    CloseHandle(file);
    return ok;
}
bool Read(const std::wstring& path, std::string& bytes)
{
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    char data[64]{};
    DWORD count = 0;
    const bool ok = ReadFile(file, data, sizeof(data), &count, nullptr) && count < sizeof(data);
    CloseHandle(file);
    if (ok) bytes.assign(data, count);
    return ok;
}
// Independent stream enumeration and exact byte comparison; never use the
// product's stream-query or copy implementation as the test oracle.
bool ReadStreams(const std::wstring& path, Streams& result)
{
    result.clear();
    const auto extended = Extended(path);
    WIN32_FIND_STREAM_DATA data{};
    const HANDLE find = FindFirstStreamW(extended.c_str(), FindStreamInfoStandard, &data, 0);
    if (find == INVALID_HANDLE_VALUE)
        return false;
    bool ok = true;
    do
    {
        const std::wstring name = data.cStreamName;
        std::string bytes;
        if (!Read(extended + name, bytes) || !result.emplace(name, bytes).second)
        {
            ok = false;
            break;
        }
    } while (FindNextStreamW(find, &data));
    if (ok) ok = GetLastError() == ERROR_HANDLE_EOF;
    FindClose(find);
    return ok;
}
bool Matches(const std::wstring& path, const Streams& expected)
{
    Streams actual;
    return ReadStreams(path, actual) && actual == expected;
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
    if (!n || n >= MAX_PATH || !GetTempFileNameW(temp, L"SAS", 0, unique) ||
        !DeleteFileW(unique) || !CreateDirectoryW(unique, nullptr))
        return Report("private fixture", false, GetLastError()) ? 0 : 1;
    Temp root{unique};
    wchar_t volume[MAX_PATH]{};
    DWORD flags = 0;
    if (!GetVolumePathNameW(root.path.c_str(), volume, MAX_PATH) ||
        !GetVolumeInformationW(volume, nullptr, 0, nullptr, nullptr, &flags, nullptr, 0) ||
        !(flags & FILE_NAMED_STREAMS))
        return Report("BLOCKED: fixture requires named streams", false, GetLastError()) ? 0 : 1;

    const auto source = root.path + L"\\source-\u6771\u4EAC";
    const auto parent = root.path + L"\\target";
    const auto one = L"\\" + std::wstring(120, L'\u6771');
    const auto two = one + L"\\" + std::wstring(120, L'\u4EAC');
    const auto leaf = two + L"\\payload-\U0001F600.txt";
    const auto emptyFile = two + L"\\empty-\U0001F680.txt";
    if (!Dir(source) || !Dir(parent) || !Dir(source+one) || !Dir(source+two) ||
        source.size()+leaf.size() <= MAX_PATH)
        return Report("Unicode long-path fixture", false, GetLastError()) ? 0 : 1;

    const Streams primary{{L"::$DATA", std::string("\0\x81\xff\x17",4)}};
    const Streams primaryEmpty{{L"::$DATA", ""}};
    Streams original = primary, originalEmpty = primaryEmpty;
    original.emplace(L":metadata-\u8B58\u5225-\U0001F680:$DATA", std::string("x\0\xfe",3));
    original.emplace(L":empty:$DATA", "");
    originalEmpty.emplace(L":nonempty:$DATA", "stream on empty main file");
    for (const auto& fixture : {std::make_pair(source+leaf, &original), std::make_pair(source+emptyFile, &originalEmpty)})
    {
        if (!Write(Extended(fixture.first), fixture.second->at(L"::$DATA"), false))
            return Report("seed primary bytes", false, GetLastError()) ? 0 : 1;
        for (const auto& item : *fixture.second)
            if (item.first != L"::$DATA" && !Write(Extended(fixture.first)+item.first, item.second, true))
                return Report("seed named stream", false, GetLastError()) ? 0 : 1;
        if (!Matches(fixture.first, *fixture.second))
            return Report("verify source stream fixture", false) ? 0 : 1;
    }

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
    policy.ignoreAlternateStreams = true;
    bool published=false;
    const bool copied=copy(L"ignore",&policy,published);
    bool ok=Report("Ignore ADS publishes complete tree",copied && published,error);
    ok &= Report("named and empty ADS omitted, primary bytes exact",
        Matches(parent+L"\\ignore"+leaf,primary) &&
        Matches(parent+L"\\ignore"+emptyFile,primaryEmpty));

    policy.ignoreAlternateStreams = false;
    published=false;
    const bool normal=copy(L"normal",&policy,published);
    ok &= Report("disabled option retains all file streams",
        normal && published && Matches(parent+L"\\normal"+leaf,original) &&
        Matches(parent+L"\\normal"+emptyFile,originalEmpty),error);

    published=false;
    const bool clipboard=copy(L"clipboard",nullptr,published);
    ok &= Report("clipboard default retains all file streams",
        clipboard && published && Matches(parent+L"\\clipboard"+leaf,original) &&
        Matches(parent+L"\\clipboard"+emptyFile,originalEmpty),error);

    policy.ignoreAlternateStreams = true;
    published=true;
    const bool collision=copy(L"normal",&policy,published);
    ok &= Report("collision preserves existing named streams and bytes",
        !collision && !published && Matches(parent+L"\\normal"+leaf,original) &&
        Matches(parent+L"\\normal"+emptyFile,originalEmpty),error);
    ok &= Report("original stream inventories unchanged",
        Matches(source+leaf,original) && Matches(source+emptyFile,originalEmpty));

    std::error_code ec;
    fs::remove_all(Extended(root.path),ec);
    ok &= Report("fixture cleanup",!ec);
    if (!ec) root.path.clear();
    return ok ? 0 : 1;
}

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
bool ReadStreams(const std::wstring& path, Streams& result, bool directory)
{
    result.clear();
    const auto extended = Extended(path);
    WIN32_FIND_STREAM_DATA data{};
    const HANDLE find = FindFirstStreamW(extended.c_str(), FindStreamInfoStandard, &data, 0);
    if (find == INVALID_HANDLE_VALUE)
        return directory && GetLastError() == ERROR_HANDLE_EOF;
    bool ok = true;
    do
    {
        const std::wstring name = data.cStreamName;
        if (directory && name == L"::$DATA")
            continue;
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
bool Matches(const std::wstring& path, const Streams& expected, bool directory = false)
{
    Streams actual;
    return ReadStreams(path, actual, directory) && actual == expected;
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
    if (!n || n >= MAX_PATH || !GetTempFileNameW(temp, L"SNS", 0, unique) ||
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
    const std::wstring emptyDir = L"\\empty-\u5927\u962A";
    if (!Dir(source) || !Dir(parent) || !Dir(source+one) || !Dir(source+two) ||
        !Dir(source+emptyDir) || source.size()+leaf.size() <= MAX_PATH)
        return Report("Unicode long-path fixture", false, GetLastError()) ? 0 : 1;
    const Streams rootStreams{{L":root-\u8B58\u5225:$DATA",std::string("\0\xff\x17",3)},
                              {L":empty:$DATA",""}};
    const Streams childStreams{{L":child-\U0001F680:$DATA",std::string("x\0",2)}};
    const Streams emptyStreams{{L":empty-dir:$DATA","abc"}};
    const Streams primary{{L"::$DATA",std::string("\0\x81\xff\x17",4)}};
    Streams fileStreams=primary;
    fileStreams.emplace(L":file:$DATA","abcde");
    fileStreams.emplace(L":empty:$DATA","");
    if (!Write(Extended(source+leaf), primary.begin()->second, false))
        return Report("seed primary bytes", false, GetLastError()) ? 0 : 1;
    for (const auto& fixture : {std::make_pair(source,&rootStreams),
        std::make_pair(source+two,&childStreams),std::make_pair(source+emptyDir,&emptyStreams),
        std::make_pair(source+leaf,static_cast<const Streams*>(&fileStreams))})
    {
        for (const auto& item : *fixture.second)
            if (item.first != L"::$DATA" && !Write(Extended(fixture.first)+item.first,item.second,true))
                return Report("seed named stream", false, GetLastError()) ? 0 : 1;
        if (!Matches(fixture.first,*fixture.second,fixture.first!=source+leaf))
            return Report("verify source stream fixture", false) ? 0 : 1;
    }
    Utf16DiskPath s,p;
    if (!Own(source,s) || !Own(parent,p)) return 1;
    DWORD error=ERROR_SUCCESS;
    auto copy = [&](const wchar_t* name, const UnicodeTreeCopyPolicy* policy,
                    ULONGLONG& budget, bool& published)
    {
        Utf16DiskPath target;
        if (!Own(parent+L"\\"+name,target)) return false;
        return CopyUnicodeClipboardTree(s,p,target,budget,error,policy,nullptr,&published);
    };
    auto full = [&](const std::wstring& base)
    {
        return Matches(base,rootStreams,true) && Matches(base+two,childStreams,true) &&
            Matches(base+emptyDir,emptyStreams,true) && Matches(base+leaf,fileStreams);
    };
    UnicodeTreeCopyPolicy policy{};
    policy.preserveNamedStreams=true;
    bool published=true;
    ULONGLONG budget=16; // independent sum: 4 main + 3 root + 2 child + 3 empty dir + 5 file = 17
    const bool over=copy(L"over",&policy,budget,published);
    std::error_code ec;
    bool ok=Report("all named bytes count against prepublication budget",
        !over && !published && error==ERROR_FILE_TOO_LARGE &&
        fs::is_empty(Extended(parent),ec) && !ec,error);
    budget=17;
    published=false;
    const bool copied=copy(L"preserve",&policy,budget,published);
    ok &= Report("exact budget publishes root, nested, empty directory and file ADS",
        copied && published && budget==0 && full(parent+L"\\preserve"),error);

    policy.skipEmptyDirectories=true;
    budget=14;
    published=false;
    const bool pruned=copy(L"pruned",&policy,budget,published);
    ok &= Report("pruned directory ADS not copied or charged",
        pruned && published && budget==0 &&
        Matches(parent+L"\\pruned",rootStreams,true) &&
        Matches(parent+L"\\pruned"+two,childStreams,true) &&
        Matches(parent+L"\\pruned"+leaf,fileStreams) &&
        GetFileAttributesW(Extended(parent+L"\\pruned"+emptyDir).c_str())==INVALID_FILE_ATTRIBUTES,error);

    policy.skipEmptyDirectories=false;
    policy.ignoreAlternateStreams=true;
    budget=4;
    published=false;
    const bool ignored=copy(L"ignore",&policy,budget,published);
    ok &= Report("Ignore ADS omits file and directory ADS without charging their bytes",
        ignored && published && budget==0 &&
        Matches(parent+L"\\ignore",{},true) &&
        Matches(parent+L"\\ignore"+two,{},true) &&
        Matches(parent+L"\\ignore"+emptyDir,{},true) &&
        Matches(parent+L"\\ignore"+leaf,primary),error);

    policy.ignoreAlternateStreams=false;
    budget=17;
    published=true;
    const bool collision=copy(L"preserve",&policy,budget,published);
    ok &= Report("existing tree never overwritten",!collision && !published &&
        full(parent+L"\\preserve"),error);

    // A held staging-directory handle may acquire a stream after the initial
    // inventory check. Opening that name must never return a writable handle.
    const auto target = parent + L"\\preserve";
    HANDLE targetHandle = CreateFileW(Extended(target).c_str(), GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (targetHandle == INVALID_HANDLE_VALUE)
        return Report("open owned directory for stream collision check", false, GetLastError()) ? 0 : 1;
    HANDLE streamHandle = INVALID_HANDLE_VALUE;
    std::wstring existing = L":root-\u8B58\u5225:$DATA";
    const DWORD streamError = NamedStreamsDetail::CreateAlternateStream(targetHandle, existing, streamHandle);
    CloseHandle(targetHandle);
    ok &= Report("existing stream never returned for writing or overwritten",
        streamError == ERROR_ALREADY_EXISTS && streamHandle == INVALID_HANDLE_VALUE && full(target), streamError);
    if (streamHandle != INVALID_HANDLE_VALUE)
        CloseHandle(streamHandle);

    ok &= Report("source directory and file ADS unchanged",full(source));
    ec.clear();
    fs::remove_all(Extended(root.path),ec);
    ok &= Report("fixture cleanup",!ec);
    if (!ec) root.path.clear();
    return ok ? 0 : 1;
}

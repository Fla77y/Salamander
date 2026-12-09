// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/win32_unicode_clipboard_files.h"
#include <filesystem>
#include <cstdio>

namespace
{
using namespace Salamander;
namespace fs = std::filesystem;
constexpr DWORD mask = FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_NOT_CONTENT_INDEXED;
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
    ~Temp()
    {
        if (path.empty()) return;
        std::error_code ec;
        for (fs::recursive_directory_iterator it(Extended(path), ec), end; !ec && it != end; it.increment(ec))
            SetFileAttributesW(it->path().c_str(), FILE_ATTRIBUTE_NORMAL);
        ec.clear();
        fs::remove_all(Extended(path), ec);
    }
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
    const DWORD expected[]{FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_NOT_CONTENT_INDEXED,
        FILE_ATTRIBUTE_NOT_CONTENT_INDEXED, 0, FILE_ATTRIBUTE_READONLY};
    for (std::size_t i=0; i<4; ++i)
        if (!SeedFlags(source+relative[i], expected[i]))
            return Report("seed independent directory flags", false, GetLastError()) ? 0 : 1;

    const auto sourceFile = Extended(source+leaf);
    const DWORD fileFlags = FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_NOT_CONTENT_INDEXED;
    if (!SetFileAttributesW(sourceFile.c_str(), fileFlags)) return 1;
    const auto hasFileFlags = [&](const std::wstring& path, DWORD flags) {
        const DWORD actual = GetFileAttributesW(Extended(path).c_str());
        const DWORD readError = actual == INVALID_FILE_ATTRIBUTES ? GetLastError() : ERROR_SUCCESS;
        const bool matches = actual != INVALID_FILE_ATTRIBUTES && !(actual & FILE_ATTRIBUTE_DIRECTORY) &&
            (actual & mask) == flags;
        if (!matches)
            std::printf("  expected file flags 0x%08lX; actual 0x%08lX; mask 0x%08lX (Win32 %lu)\n",
                flags, actual, mask, readError);
        return matches;
    };
    Utf16DiskPath s,p;
    if (!Own(source,s) || !Own(parent,p)) return 1;
    DWORD error=ERROR_SUCCESS;
    BY_HANDLE_FILE_INFORMATION rootInfo{};
    HANDLE rootHandle=OpenUnicodeClipboardSource(Extended(source),DROPEFFECT_COPY,rootInfo,error,false,true);
    if (rootHandle == INVALID_HANDLE_VALUE) return Report("open actual source directory",false,error) ? 0 : 1;
    const bool disabledResolved=ResolveUnicodeCopyReadOnly(false,s,rootHandle);
    const bool enabledResolved=ResolveUnicodeCopyReadOnly(true,s,rootHandle);
    CloseHandle(rootHandle);
    wchar_t volumeRoot[MAX_PATH]{};
    if (!GetVolumePathNameW(root.path.c_str(),volumeRoot,MAX_PATH)) return 1;
    const UINT drive=GetDriveTypeW(volumeRoot);
    bool resolvedOk=Report("disabled optical policy on real source",!disabledResolved);
    if (drive == DRIVE_FIXED || drive == DRIVE_RAMDISK || drive == DRIVE_REMOVABLE)
        resolvedOk &= Report("writable local source does not clear read-only",!enabledResolved);
    auto copy = [&](const wchar_t* name, const UnicodeTreeCopyPolicy* policy, bool& published,
                    ULONGLONG budget=4)
    {
        Utf16DiskPath target;
        if (!Own(parent+L"\\"+name,target)) return false;
        return CopyUnicodeClipboardTree(s,p,target,budget,error,policy,nullptr,&published);
    };
    UnicodeTreeCopyPolicy policy{};
    policy.copyBasicDirectoryAttributes=true;
    bool published=false;
    const bool copied=copy(L"attributes",&policy,published);
    bool ok=Report("F5 policy publishes complete tree",copied && published,error) && resolvedOk;
    for (std::size_t i=0; i<4; ++i)
        ok &= Report("exact root/nested/empty directory flags",
            HasFlags(parent+L"\\attributes"+relative[i],expected[i]));
    ok &= Report("published bytes",Payload(parent+L"\\attributes"+leaf,false));
    ok &= Report("ordinary file flags retained",hasFileFlags(parent+L"\\attributes"+leaf,fileFlags));
    ok &= Report("optical policy disabled",!ShouldClearUnicodeCopyReadOnly(false,DRIVE_CDROM,L"CDFS"));
    ok &= Report("local CD and remote CDFS policy",ShouldClearUnicodeCopyReadOnly(true,DRIVE_CDROM,L"UDF") &&
        ShouldClearUnicodeCopyReadOnly(true,DRIVE_REMOTE,L"cDfS"));
    ok &= Report("fixed, remote NTFS, unknown and remote UDF retain read-only",
        !ShouldClearUnicodeCopyReadOnly(true,DRIVE_FIXED,L"CDFS") &&
        !ShouldClearUnicodeCopyReadOnly(true,DRIVE_REMOTE,L"NTFS") &&
        !ShouldClearUnicodeCopyReadOnly(true,DRIVE_REMOTE,L"UDF") &&
        !ShouldClearUnicodeCopyReadOnly(true,DRIVE_UNKNOWN,nullptr) &&
        !ShouldClearUnicodeCopyReadOnly(true,DRIVE_REMOTE,nullptr));

    policy.clearReadOnly=true; // simulate resolved optical policy on the private writable fixture
    published=false;
    const bool cleared=copy(L"cleared",&policy,published);
    ok &= Report("resolved optical policy publishes complete tree",cleared && published,error);
    for (std::size_t i=0; i<4; ++i)
        ok &= Report("read-only cleared, indexing flag unchanged",
            HasFlags(parent+L"\\cleared"+relative[i],expected[i] & ~FILE_ATTRIBUTE_READONLY));
    ok &= Report("file read-only cleared, indexing and bytes preserved",
        hasFileFlags(parent+L"\\cleared"+leaf,FILE_ATTRIBUTE_NOT_CONTENT_INDEXED) &&
        Payload(parent+L"\\cleared"+leaf,false));
    policy.clearReadOnly=false;

    published=false;
    const bool clipboard=copy(L"clipboard",nullptr,published);
    const DWORD clipboardRoot=GetFileAttributesW(Extended(parent+L"\\clipboard").c_str());
    const DWORD clipboardChild=GetFileAttributesW(Extended(parent+L"\\clipboard"+one).c_str());
    ok &= Report("clipboard does not apply the F5 directory read-only/indexing policy",
        clipboard && published && clipboardRoot != INVALID_FILE_ATTRIBUTES &&
        clipboardChild != INVALID_FILE_ATTRIBUTES &&
        !(clipboardRoot & FILE_ATTRIBUTE_READONLY) &&
        hasFileFlags(parent+L"\\clipboard"+leaf,fileFlags) &&
        Payload(parent+L"\\clipboard"+leaf,false),error);

    published=true;
    const bool collision=copy(L"attributes",&policy,published);
    ok &= Report("existing tree never overwritten",!collision && !published &&
        HasFlags(parent+L"\\attributes",expected[0]) &&
        Payload(parent+L"\\attributes"+leaf,false),error);
    for (std::size_t i=0; i<4; ++i)
        ok &= Report("source flags unchanged",HasFlags(source+relative[i],expected[i]));
    ok &= Report("source file flags and bytes unchanged",hasFileFlags(source+leaf,fileFlags) && Payload(source+leaf,false));

    // An indexed-excluded destination must not impose its flag on an ordinary
    // source file. Keep the original three copy cases independent of this fixture.
    const std::wstring plain = two + L"\\plain.txt";
    if (!Payload(source+plain,true) ||
        !SetFileAttributesW(Extended(source+plain).c_str(),FILE_ATTRIBUTE_NORMAL) ||
        !hasFileFlags(source+plain,0) || !SeedFlags(parent,FILE_ATTRIBUTE_NOT_CONTENT_INDEXED))
        return Report("seed opposing file and destination indexing flags",false,GetLastError()) ? 0 : 1;
    published=false;
    const bool inherited=copy(L"inherited",nullptr,published,8);
    ok &= Report("clipboard publishes into indexing-excluded parent",inherited && published,error);
    ok &= Report("ordinary file does not inherit destination indexing exclusion",
        hasFileFlags(parent+L"\\inherited"+plain,0) && Payload(parent+L"\\inherited"+plain,false));
    ok &= Report("excluded source file retains both flags",
        hasFileFlags(parent+L"\\inherited"+leaf,fileFlags) && Payload(parent+L"\\inherited"+leaf,false));
    ok &= Report("both source files remain unchanged after inheritance case",
        hasFileFlags(source+plain,0) && Payload(source+plain,false) &&
        hasFileFlags(source+leaf,fileFlags) && Payload(source+leaf,false));

    std::error_code ec;
    for (fs::recursive_directory_iterator it(Extended(root.path), ec), end; !ec && it != end; it.increment(ec))
        if (!SetFileAttributesW(it->path().c_str(), FILE_ATTRIBUTE_NORMAL))
            ok = false;
    ok &= Report("fixture attributes reset",!ec);
    ec.clear();
    fs::remove_all(Extended(root.path),ec);
    ok &= Report("fixture cleanup",!ec);
    if (!ec) root.path.clear();
    return ok ? 0 : 1;
}

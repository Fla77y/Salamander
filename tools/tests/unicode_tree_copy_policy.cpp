// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/win32_unicode_clipboard_files.h"
#include "../../src/common/legacy_find_masks.h"
#include <filesystem>
#include <cstdio>
#include <string>

namespace {
namespace fs = std::filesystem;
using namespace Salamander;
std::wstring Extended(const std::wstring& path) {
    std::wstring out;
    DWORD error = ERROR_SUCCESS;
    if (!TryMakeExtendedLengthPath(path.c_str(), out, error)) return {};
    return out;
}
bool Own(const std::wstring& value, Utf16DiskPath& out) {
    Utf16PathError error;
    return Utf16DiskPath::TryCreateAbsolute(std::u16string(value.begin(),value.end()),out,error);
}
bool Dir(const std::wstring& path) {
    return CreateDirectoryW(Extended(path).c_str(),nullptr) != FALSE;
}
bool IsDir(const std::wstring& path) {
    const DWORD a = GetFileAttributesW(Extended(path).c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) != 0;
}
bool Absent(const std::wstring& path) {
    if (GetFileAttributesW(Extended(path).c_str()) != INVALID_FILE_ATTRIBUTES) return false;
    const DWORD e = GetLastError();
    return e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND;
}
bool Payload(const std::wstring& path, const std::string& expected, bool write) {
    HANDLE h = CreateFileW(Extended(path).c_str(),write ? GENERIC_WRITE : GENERIC_READ,
        FILE_SHARE_READ,nullptr,write ? CREATE_NEW : OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h == INVALID_HANDLE_VALUE) return false;
    DWORD count = 0;
    const DWORD size = static_cast<DWORD>(expected.size());
    bool ok;
    if(write) ok = WriteFile(h,expected.data(),size,&count,nullptr) && count == size;
    else {
        std::string actual(expected.size()+1,'\0');
        ok = ReadFile(h,actual.data(),size+1,&count,nullptr) && count == size &&
             actual.compare(0,expected.size(),expected) == 0;
    }
    CloseHandle(h);
    return ok;
}
struct Temp {
    std::wstring path;
    ~Temp() { if (!path.empty()) { std::error_code ec; fs::remove_all(Extended(path),ec); } }
};
bool Report(const char* label, bool ok, DWORD error = 0) {
    std::printf("%s: %s (error=%lu)\n",ok ? "PASS" : "FAIL",label,error);
    return ok;
}
struct Criteria { LegacyFindMasks masks; bool rejectAll = false; };
bool Match(void* context, std::wstring_view name, const WIN32_FILE_ATTRIBUTE_DATA& attributes) {
    auto& c = *static_cast<Criteria*>(context);
    return !c.rejectAll && c.masks.Matches(name) &&
           attributes.nFileSizeHigh == 0 && attributes.nFileSizeLow == 4;
}
}
int main()
{
    wchar_t temp[MAX_PATH]{}, unique[MAX_PATH]{};
    const DWORD length = GetTempPathW(MAX_PATH,temp);
    if (!length || length >= MAX_PATH || !GetTempFileNameW(temp,L"SAL",0,unique) ||
        !DeleteFileW(unique) || !CreateDirectoryW(unique,nullptr))
        return Report("private fixture",false,GetLastError()) ? 0 : 1;
    Temp root{unique};
    const auto src = root.path+L"\\source-\u6771\u4EAC";
    const auto parent = root.path+L"\\dest";
    const auto mid = L"\\"+std::wstring(120,L'\u6771');
    const auto nested = mid+L"\\"+std::wstring(120,L'\u4EAC');
    const std::wstring leaf=L"\\keep-\U0001F600.txt", excluded=L"\\locked.bin";
    if (!Dir(src) || !Dir(parent) || !Dir(src+mid) || !Dir(src+nested) ||
        !Dir(src+L"\\empty") || !Dir(src+L"\\filtered") ||
        !Payload(src+nested+leaf,"keep",true) ||
        !Payload(src+nested+excluded,"locked",true) ||
        !Payload(src+L"\\filtered\\small.txt","x",true))
        return Report("Unicode long-path fixture",false,GetLastError()) ? 0 : 1;
    if (src.size()+nested.size()+leaf.size() <= MAX_PATH)
        return Report("fixture exceeds MAX_PATH",false) ? 0 : 1;
    Utf16DiskPath s,p;
    if (!Own(src,s) || !Own(parent,p)) return 1;
    Criteria criteria;
    size_t offset=0;
    if (!criteria.masks.Prepare(L"*.txt",offset,false)) return 1;
    UnicodeTreeCopyPolicy policy{&criteria,Match,true};
    DWORD error = 0;
    BY_HANDLE_FILE_INFORMATION id{};
    HANDLE source = CreateFileW(Extended(src).c_str(),FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS,nullptr);
    if(source == INVALID_HANDLE_VALUE) return 1;
    const bool identified = GetFileInformationByHandle(source,&id) != FALSE;
    CloseHandle(source);
    if(!identified) return 1;
    auto copy = [&](const std::wstring& name, const UnicodeTreeCopyPolicy* filter,
                    const BY_HANDLE_FILE_INFORMATION* expected, bool& published, ULONGLONG& budget) {
        Utf16DiskPath target;
        if(!Own(parent+L"\\"+name,target)) return false;
        return CopyUnicodeClipboardTree(s,p,target,budget,error,filter,expected,&published);
    };
    HANDLE lock = CreateFileW(Extended(src+nested+excluded).c_str(),GENERIC_READ,0,
        nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(lock == INVALID_HANDLE_VALUE) return 1;
    bool published=false;
    ULONGLONG budget=4;
    const bool filtered = copy(L"filtered", &policy,&id,published,budget);
    CloseHandle(lock);
    const auto filteredPath = parent+L"\\filtered";
    bool ok = Report("filter exact Unicode leaf, excluded locked file, bytes and empty directories",
        filtered && published && budget==0 && Payload(filteredPath+nested+leaf,"keep",false) &&
        Absent(filteredPath+nested+excluded) && Absent(filteredPath+L"\\empty") &&
        Absent(filteredPath+L"\\filtered"),error);
    policy.skipEmptyDirectories=false;
    budget=4; published=false;
    const bool keepEmpty = copy(L"keep-empty",&policy,&id,published,budget);
    ok &= Report("preserve empty directories when option disabled",keepEmpty && published && budget==0 &&
        IsDir(parent+L"\\keep-empty\\empty") && IsDir(parent+L"\\keep-empty\\filtered") &&
        Payload(parent+L"\\keep-empty"+nested+leaf,"keep",false),error);
    policy.skipEmptyDirectories=true; criteria.rejectAll=true;
    budget=0; published=true;
    const bool noOp = copy(L"nothing",&policy,&id,published,budget);
    ok &= Report("entire filtered tree is a no-op",noOp && !published && budget==0 &&
        error==ERROR_SUCCESS && Absent(parent+L"\\nothing"),error);
    criteria.rejectAll=false;
    auto wrong=id; wrong.nFileIndexLow ^= 1u;
    budget=4; published=true;
    const bool stale = copy(L"stale",&policy,&wrong,published,budget);
    ok &= Report("stale root identity rejected",!stale && !published &&
        error==ERROR_FILE_INVALID && Absent(parent+L"\\stale"),error);
    budget=3; published=true;
    const bool tooBig = copy(L"budget",&policy,&id,published,budget);
    ok &= Report("included payload budget enforced",!tooBig && !published &&
        error==ERROR_FILE_TOO_LARGE && Absent(parent+L"\\budget"),error);
    if (!Dir(parent+L"\\collision") || !Payload(parent+L"\\collision\\sentinel","foreign",true)) return 1;
    budget=4; published=true;
    const bool collision = copy(L"collision",&policy,&id,published,budget);
    ok &= Report("collision preserves existing directory and data",!collision && !published &&
        Payload(parent+L"\\collision\\sentinel","foreign",false) &&
        Absent(parent+L"\\collision"+nested),error);
    budget=11; published=false;
    const bool clipboard = copy(L"clipboard",nullptr,nullptr,published,budget);
    ok &= Report("unfiltered clipboard behavior preserved",clipboard && published && budget==0 &&
        Payload(parent+L"\\clipboard"+nested+leaf,"keep",false) &&
        Payload(parent+L"\\clipboard"+nested+excluded,"locked",false) &&
        Payload(parent+L"\\clipboard\\filtered\\small.txt","x",false) &&
        IsDir(parent+L"\\clipboard\\empty"),error);
    ok &= Report("source files intact",Payload(src+nested+leaf,"keep",false) &&
        Payload(src+nested+excluded,"locked",false) && Payload(src+L"\\filtered\\small.txt","x",false));
    std::error_code ec;
    fs::remove_all(Extended(root.path),ec);
    ok &= Report("fixture cleanup",!ec && Absent(root.path));
    if(!ec) root.path.clear();
    return ok ? 0 : 1;
}

// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/common/win32_unicode_clipboard_files.h"
#include <sddl.h>
#include <filesystem>
#include <cstdio>
#include <stdexcept>
#include <map>

namespace
{
using namespace Salamander;
namespace fs = std::filesystem;
void Require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}
struct Handle
{
    HANDLE value;
    ~Handle() { if (value != INVALID_HANDLE_VALUE) CloseHandle(value); }
};
struct Local
{
    HLOCAL value = nullptr;
    ~Local() { if (value) LocalFree(value); }
};
std::wstring Extended(const std::wstring& path)
{
    std::wstring extended;
    DWORD error = ERROR_SUCCESS;
    Require(TryMakeExtendedLengthPath(path.c_str(), extended, error), "extended path");
    return extended;
}
Utf16DiskPath Own(const std::wstring& path)
{
    Utf16DiskPath owned;
    Utf16PathError error;
    Require(Utf16DiskPath::TryCreateAbsolute(std::u16string(path.begin(), path.end()), owned, error),
        "validated path");
    return owned;
}
Handle Open(const std::wstring& path, DWORD access)
{
    return Handle{CreateFileW(Extended(path).c_str(), access, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr)};
}
std::wstring SidString(PSID sid)
{
    LPWSTR text = nullptr;
    Require(sid && ConvertSidToStringSidW(sid, &text), "SID text");
    Local local{text};
    return text;
}
std::wstring UserSid()
{
    HANDLE raw = INVALID_HANDLE_VALUE;
    Require(OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &raw) != FALSE, "process token");
    Handle token{raw};
    DWORD bytes = 0;
    Require(!GetTokenInformation(token.value, TokenUser, nullptr, 0, &bytes) &&
        GetLastError() == ERROR_INSUFFICIENT_BUFFER && bytes != 0, "token size");
    std::vector<BYTE> buffer(bytes);
    Require(GetTokenInformation(token.value, TokenUser, buffer.data(), bytes, &bytes) != FALSE, "token user");
    return SidString(reinterpret_cast<TOKEN_USER*>(buffer.data())->User.Sid);
}
void MakeDir(const std::wstring& path)
{
    Require(CreateDirectoryW(Extended(path).c_str(), nullptr) != FALSE, "create private directory");
}
void SetDacl(const std::wstring& path, const std::wstring& sddl, const char* fixtureName)
{
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    Require(ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl.c_str(), SDDL_REVISION_1,
        &descriptor, nullptr) != FALSE, "build fixture SDDL");
    Local local{descriptor};
    PACL acl = nullptr;
    BOOL present = FALSE, defaulted = FALSE;
    Require(GetSecurityDescriptorDacl(descriptor, &present, &acl, &defaulted) && present && acl,
        "fixture DACL");
    // SetSecurityInfo can inspect existing security and propagate inheritable
    // ACEs on directories. Give the fixture setter read/list access as well
    // as WRITE_DAC; do not change the DACL or the denied-handle test.
    auto file = Open(path, GENERIC_READ | WRITE_DAC);
    if (file.value == INVALID_HANDLE_VALUE)
    {
        const DWORD error = GetLastError();
        std::fprintf(stderr, "Fixture DACL: %s (%zu UTF-16 units), CreateFileW(GENERIC_READ | WRITE_DAC) failed (Win32 %lu)\n",
            fixtureName, path.size(), error);
        Require(false, "open independent protected fixture DACL");
    }
    const DWORD error = SetSecurityInfo(file.value, SE_FILE_OBJECT,
        DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION,
        nullptr, nullptr, acl, nullptr);
    if (error != ERROR_SUCCESS)
    {
        // SetSecurityInfo returns its Win32 status directly, not via GetLastError.
        std::fprintf(stderr, "Fixture DACL: %s (%zu UTF-16 units), SetSecurityInfo failed (Win32 %lu)\n",
            fixtureName, path.size(), error);
        Require(false, "set independent protected fixture DACL");
    }
}

// Independent comparison of owner/group/protection and every ordered ACE,
// including inherited ACEs. No production comparator or setter is used.
struct Signature
{
    std::wstring owner, group;
    bool protectedDacl = false;
    bool nullDacl = false;
    std::vector<std::vector<BYTE>> aces;
    bool operator==(const Signature& other) const
    {
        return owner == other.owner && group == other.group && protectedDacl == other.protectedDacl &&
            nullDacl == other.nullDacl && aces == other.aces;
    }
};
Signature ReadSecurity(const std::wstring& path)
{
    auto file = Open(path, READ_CONTROL);
    Require(file.value != INVALID_HANDLE_VALUE, "open independent security reader");
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    PSID owner = nullptr, group = nullptr;
    PACL acl = nullptr;
    Require(GetSecurityInfo(file.value, SE_FILE_OBJECT,
        OWNER_SECURITY_INFORMATION | GROUP_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION,
        &owner, &group, &acl, nullptr, &descriptor) == ERROR_SUCCESS, "read independent security");
    Local local{descriptor};
    SECURITY_DESCRIPTOR_CONTROL control{};
    DWORD revision = 0;
    Require(GetSecurityDescriptorControl(descriptor, &control, &revision) != FALSE, "read control");
    Signature signature{SidString(owner), SidString(group), (control & SE_DACL_PROTECTED) != 0, acl == nullptr, {}};
    if (acl)
    {
        for (DWORD i = 0; i < acl->AceCount; ++i)
        {
            LPVOID raw = nullptr;
            Require(GetAce(acl, i, &raw) != FALSE, "read ACE");
            const auto* ace = static_cast<const ACE_HEADER*>(raw);
            const auto* bytes = static_cast<const BYTE*>(raw);
            signature.aces.emplace_back(bytes, bytes + ace->AceSize);
        }
    }
    return signature;
}
void Write(const std::wstring& path, BYTE seed)
{
    Handle file{CreateFileW(Extended(path).c_str(), GENERIC_WRITE, FILE_SHARE_READ,
        nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr)};
    Require(file.value != INVALID_HANDLE_VALUE, "create fixture file");
    const BYTE data[]{seed, 0, 0xfe, 0x81};
    DWORD written = 0;
    Require(WriteFile(file.value, data, static_cast<DWORD>(sizeof(data)), &written, nullptr) &&
        written == sizeof(data), "fixture bytes");
}
void CheckBytes(const std::wstring& path, BYTE seed)
{
    auto file = Open(path, GENERIC_READ);
    Require(file.value != INVALID_HANDLE_VALUE, "open copied file");
    BYTE actual[5]{};
    const BYTE expected[]{seed, 0, 0xfe, 0x81};
    DWORD bytes = 0;
    Require(ReadFile(file.value, actual, static_cast<DWORD>(sizeof(actual)), &bytes, nullptr) &&
        bytes == sizeof(expected) && std::memcmp(actual, expected, sizeof(expected)) == 0, "exact bytes");
}
struct Temp
{
    std::wstring root;
    ~Temp()
    {
        if (!root.empty())
        {
            std::error_code ec;
            fs::remove_all(Extended(root), ec);
        }
    }
};
std::size_t Entries(const std::wstring& path)
{
    std::size_t count = 0;
    for (const auto& entry : fs::recursive_directory_iterator(Extended(path)))
    {
        (void)entry;
        ++count;
    }
    return count;
}
}
int main()
{
    try
    {
        wchar_t temp[MAX_PATH]{}, volume[MAX_PATH]{}, unique[MAX_PATH]{};
        const DWORD length = GetTempPathW(MAX_PATH, temp);
        Require(length && length < MAX_PATH && GetVolumePathNameW(temp, volume, MAX_PATH), "temporary volume");
        DWORD flags = 0;
        Require(GetVolumeInformationW(volume, nullptr, 0, nullptr, nullptr, &flags, nullptr, 0) != FALSE,
            "volume flags");
        if (!(flags & FILE_PERSISTENT_ACLS))
        {
            std::puts("SKIP: temporary volume has no persistent ACLs");
            return 0;
        }
        Require(GetTempFileNameW(temp, L"SAC", 0, unique) && DeleteFileW(unique) &&
            CreateDirectoryW(unique, nullptr), "private fixture");
        Temp fixture{unique};
        const auto source = fixture.root + L"\\source-\u6771\u4EAC";
        const auto parent = fixture.root + L"\\target";
        const auto first = L"\\" + std::wstring(120, L'\u6771');
        const auto second = first + L"\\" + std::wstring(120, L'\u4EAC');
        const auto empty = second + L"\\empty";
        const auto protectedFile = second + L"\\protected-\U0001F600.txt";
        const auto inheritedFile = second + L"\\inherited-\u6771.txt";
        const auto sid = UserSid();
        const auto grant = L"D:P(A;OICI;FA;;;" + sid + L")";
        MakeDir(source);
        MakeDir(parent);
        SetDacl(source, grant + L"(A;OICI;FR;;;AU)", "source root");
        SetDacl(parent, grant + L"(A;OICI;FR;;;WD)", "target parent");
        MakeDir(source + first);
        MakeDir(source + second);
        SetDacl(source + second, grant + L"(A;OICI;FR;;;SY)", "nested source directory");
        MakeDir(source + empty);
        Write(source + protectedFile, 0x13);
        Write(source + inheritedFile, 0x27);
        SetDacl(source + protectedFile, L"D:P(A;;FA;;;" + sid + L")(A;;FR;;;AU)", "protected source file");
        Require((source + protectedFile).size() > MAX_PATH, "actual long Unicode file");
        const std::vector<std::wstring> relative{L"", first, second, empty, protectedFile, inheritedFile};
        std::map<std::wstring, Signature> expected;
        for (const auto& name : relative)
            expected.emplace(name, ReadSecurity(source + name));
        Require(expected.at(L"").protectedDacl && !expected.at(first).protectedDacl &&
            expected.at(second).protectedDacl && !expected.at(empty).protectedDacl &&
            expected.at(protectedFile).protectedDacl && !expected.at(inheritedFile).protectedDacl,
            "distinct protected and inherited security fixtures");
        Require(!(expected.at(L"") == ReadSecurity(parent)), "distinct destination security");

        UnicodeTreeCopyPolicy policy{};
        policy.copySecurity = true;
        DWORD error = ERROR_SUCCESS;
        const auto src = Own(source), dstParent = Own(parent);
        const auto copy = [&](const wchar_t* name, bool& published)
        {
            ULONGLONG budget = 8;
            return CopyUnicodeClipboardTree(src, dstParent, Own(parent + L"\\" + name),
                budget, error, &policy, nullptr, &published);
        };
        bool published = false;
        Require(copy(L"preserve", published) && published, "Copy Security publication");
        const auto preserved = parent + L"\\preserve";
        Require(Entries(preserved) == relative.size() - 1, "exact preserved tree inventory");
        for (const auto& name : relative)
            Require(ReadSecurity(preserved + name) == expected.at(name), "owner/group/protection and ordered ACEs");
        CheckBytes(preserved + protectedFile, 0x13);
        CheckBytes(preserved + inheritedFile, 0x27);

        // Default mode must retain the actual destination's inheritance,
        // not install the source's explicitly protected descriptor.
        policy.copySecurity = false;
        published = false;
        Require(copy(L"default", published) && published, "default publication");
        const auto ordinary = parent + L"\\default";
        Require(Entries(ordinary) == relative.size() - 1, "exact default tree inventory");
        for (const auto& name : relative)
            Require(!ReadSecurity(ordinary + name).protectedDacl, "default inheritance remains unprotected");
        Require(!(ReadSecurity(ordinary) == expected.at(L"")), "default target DACL differs from source");
        CheckBytes(ordinary + protectedFile, 0x13);
        CheckBytes(ordinary + inheritedFile, 0x27);

        // A colliding tree may not have its security or bytes altered.
        policy.copySecurity = true;
        const auto guard = parent + L"\\guard";
        MakeDir(guard);
        SetDacl(guard, grant + L"(A;OICI;FR;;;AN)", "collision guard directory");
        Write(guard + L"\\foreign.bin", 0x55);
        const auto guardSignature = ReadSecurity(guard);
        const auto foreignSignature = ReadSecurity(guard + L"\\foreign.bin");
        published = true;
        Require(!copy(L"guard", published) && !published && error == ERROR_ALREADY_EXISTS,
            "colliding security target refused");
        Require(ReadSecurity(guard) == guardSignature &&
            ReadSecurity(guard + L"\\foreign.bin") == foreignSignature && Entries(guard) == 1, "collision security unchanged");
        CheckBytes(guard + L"\\foreign.bin", 0x55);
        Require(Entries(parent) == 3 + 2 * (relative.size() - 1) + 1, "no extra staging");

        // A handle without WRITE_DAC may not report a successful ACL update.
        {
            auto original = Open(source + protectedFile, READ_CONTROL);
            auto denied = Open(guard + L"\\foreign.bin", READ_CONTROL);
            UnicodeFileOperationsDetail::CopySecuritySnapshot snapshot;
            Require(snapshot.Read(original.value) == ERROR_SUCCESS, "snapshot source");
            Require(snapshot.Apply(denied.value) == ERROR_ACCESS_DENIED, "missing WRITE_DAC fails");
        }
        Require(ReadSecurity(guard + L"\\foreign.bin") == foreignSignature, "denied security unchanged");
        for (const auto& name : relative)
            Require(ReadSecurity(source + name) == expected.at(name), "source security unchanged");
        Require(Entries(source) == relative.size() - 1, "exact source inventory");
        CheckBytes(source + protectedFile, 0x13);
        CheckBytes(source + inheritedFile, 0x27);
        std::error_code ec;
        fs::remove_all(Extended(fixture.root), ec);
        Require(!ec && !fs::exists(Extended(fixture.root)), "fixture cleanup");
        fixture.root.clear();
        std::puts("PASS: recursive Unicode Copy Security owner/group/protected and inherited ACEs, default, collision and denied handle.");
        return 0;
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "FAIL: %s\n", e.what());
        return 1;
    }
}

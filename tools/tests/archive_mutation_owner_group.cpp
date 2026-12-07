// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/plugins/7zip/mutation_original.h"
#include <sddl.h>
#include <aclapi.h>
#include <initializer_list>
#include <vector>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>

namespace
{
namespace fs = std::filesystem;
using Salamander::ArchiveMutationOriginal;
using Salamander::ArchiveMutationStage;
using Inventory = std::map<std::wstring, std::string>;

void Require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

struct Fixture
{
    fs::path Root;
    Fixture()
    {
        const auto parent = fs::temp_directory_path();
        for (unsigned i = 0; i != 32; ++i)
        {
            const auto candidate = parent / (L"OpenSal-MutationOwnerGroup-" +
                std::to_wstring(GetCurrentProcessId()) + L"-" +
                std::to_wstring(GetTickCount64()) + L"-" + std::to_wstring(i));
            if (fs::create_directory(candidate))
            {
                Root = candidate;
                return;
            }
        }
        throw std::runtime_error("cannot create private fixture");
    }
    ~Fixture()
    {
        std::error_code error;
        fs::remove_all(Root, error);
    }
    Fixture(const Fixture&) = delete;
    Fixture& operator=(const Fixture&) = delete;
};

struct Handle
{
    HANDLE Value = INVALID_HANDLE_VALUE;
    Handle() = default;
    ~Handle() { if (Value != INVALID_HANDLE_VALUE) CloseHandle(Value); }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
};

void Write(const fs::path& path, const std::string& bytes)
{
    std::ofstream out(path, std::ios::binary);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.close();
    Require(static_cast<bool>(out), "fixture write failed");
}

Inventory ReadInventory(const fs::path& root)
{
    Inventory result;
    for (const auto& entry : fs::directory_iterator(root))
    {
        Require(entry.is_regular_file(), "unexpected fixture object");
        std::ifstream in(entry.path(), std::ios::binary);
        Require(static_cast<bool>(in), "cannot open fixture bytes");
        const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        Require(!in.bad(), "fixture read failed");
        result.emplace(entry.path().filename().wstring(), bytes);
    }
    return result;
}

BY_HANDLE_FILE_INFORMATION Identity(HANDLE handle)
{
    BY_HANDLE_FILE_INFORMATION info{};
    Require(GetFileInformationByHandle(handle, &info) != FALSE, "identity query failed");
    return info;
}

BY_HANDLE_FILE_INFORMATION Identity(const fs::path& path)
{
    Handle handle;
    handle.Value = CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    Require(handle.Value != INVALID_HANDLE_VALUE, "cannot open identity");
    return Identity(handle.Value);
}

bool SameIdentity(const BY_HANDLE_FILE_INFORMATION& a, const BY_HANDLE_FILE_INFORMATION& b)
{
    return a.dwVolumeSerialNumber == b.dwVolumeSerialNumber &&
        a.nFileIndexHigh == b.nFileIndexHigh && a.nFileIndexLow == b.nFileIndexLow;
}

struct LocalMemory
{
    HLOCAL Value = nullptr;
    LocalMemory() = default;
    ~LocalMemory() { if (Value) LocalFree(Value); }
    LocalMemory(const LocalMemory&) = delete;
    LocalMemory& operator=(const LocalMemory&) = delete;
};

std::wstring CurrentUserSid()
{
    Handle token;
    Require(OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token.Value) != FALSE,
        "cannot open process token");
    DWORD size = 0;
    Require(!GetTokenInformation(token.Value, TokenUser, nullptr, 0, &size) &&
        GetLastError() == ERROR_INSUFFICIENT_BUFFER && size != 0,
        "cannot size token user");
    std::vector<BYTE> buffer(size);
    Require(GetTokenInformation(token.Value, TokenUser, buffer.data(), size, &size) != FALSE,
        "cannot query token user");
    const auto* user = reinterpret_cast<const TOKEN_USER*>(buffer.data());
    LPWSTR sid = nullptr;
    Require(ConvertSidToStringSidW(user->User.Sid, &sid) != FALSE, "cannot convert user SID");
    LocalMemory owner;
    owner.Value = sid;
    return sid;
}

std::wstring SecurityText(PSECURITY_DESCRIPTOR descriptor, SECURITY_INFORMATION fields)
{
    LPWSTR text = nullptr;
    Require(ConvertSecurityDescriptorToStringSecurityDescriptorW(descriptor,
        SDDL_REVISION_1, fields, &text, nullptr) != FALSE, "cannot convert owner/group");
    LocalMemory memory;
    memory.Value = text;
    return text;
}

std::wstring ReadSecurity(const fs::path& path, SECURITY_INFORMATION fields)
{
    DWORD size = 0;
    Require(!GetFileSecurityW(path.c_str(), fields, nullptr, 0, &size) &&
        GetLastError() == ERROR_INSUFFICIENT_BUFFER && size != 0,
        "cannot size security descriptor");
    std::vector<BYTE> buffer(size);
    Require(GetFileSecurityW(path.c_str(), fields, buffer.data(), size, &size) != FALSE,
        "cannot read security descriptor");
    return SecurityText(buffer.data(), fields);
}

std::wstring ReadSecurity(HANDLE file, SECURITY_INFORMATION fields)
{
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    Require(GetSecurityInfo(file, SE_FILE_OBJECT, fields, nullptr, nullptr, nullptr,
        nullptr, &descriptor) == ERROR_SUCCESS, "cannot read stage security");
    LocalMemory memory;
    memory.Value = descriptor;
    return SecurityText(descriptor, fields);
}

std::vector<BYTE> TokenData(HANDLE token, TOKEN_INFORMATION_CLASS kind)
{
    DWORD size = 0;
    Require(!GetTokenInformation(token, kind, nullptr, 0, &size) &&
        GetLastError() == ERROR_INSUFFICIENT_BUFFER && size != 0, "cannot size token data");
    std::vector<BYTE> bytes(size);
    Require(GetTokenInformation(token, kind, bytes.data(), size, &size) != FALSE,
        "cannot read token data");
    return bytes;
}

bool SetDifferentSid(const fs::path& path, SECURITY_INFORMATION field)
{
    Handle token;
    Require(OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token.Value) != FALSE,
        "cannot open token");
    const auto user = TokenData(token.Value, TokenUser);
    const auto groups = TokenData(token.Value, TokenGroups);
    const auto before = ReadSecurity(path, field);
    const auto* tokenUser = reinterpret_cast<const TOKEN_USER*>(user.data());
    const auto* tokenGroups = reinterpret_cast<const TOKEN_GROUPS*>(groups.data());
    auto name = path.wstring();
    auto trySid = [&](PSID sid)
    {
        const DWORD error = SetNamedSecurityInfoW(name.data(), SE_FILE_OBJECT, field,
            field == OWNER_SECURITY_INFORMATION ? sid : nullptr,
            field == GROUP_SECURITY_INFORMATION ? sid : nullptr, nullptr, nullptr);
        if (error == ERROR_INVALID_OWNER || error == ERROR_INVALID_PRIMARY_GROUP ||
            error == ERROR_ACCESS_DENIED || error == ERROR_PRIVILEGE_NOT_HELD)
            return false;
        Require(error == ERROR_SUCCESS, "unexpected fixture SID assignment error");
        return ReadSecurity(path, field) != before;
    };
    if (trySid(tokenUser->User.Sid))
        return true;
    for (DWORD i = 0; i < tokenGroups->GroupCount; ++i)
    {
        const auto& group = tokenGroups->Groups[i];
        if (!(group.Attributes & SE_GROUP_ENABLED) ||
            (group.Attributes & (SE_GROUP_USE_FOR_DENY_ONLY | SE_GROUP_INTEGRITY)) ||
            (field == OWNER_SECURITY_INFORMATION && !(group.Attributes & SE_GROUP_OWNER)))
            continue;
        if (trySid(group.Sid))
            return true;
    }
    return false;
}

void SetFixtureDacl(const fs::path& path)
{
    // Private fixture only: retain full access for the current process user
    // and SYSTEM, deny anonymous writes, and disable parent inheritance.
    const std::wstring sddl = L"D:P(D;;FW;;;AN)(A;;FA;;;" + CurrentUserSid() +
        L")(A;;FA;;;SY)";
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    Require(ConvertStringSecurityDescriptorToSecurityDescriptorW(sddl.c_str(),
        SDDL_REVISION_1, &descriptor, nullptr) != FALSE, "cannot build fixture DACL");
    LocalMemory owner;
    owner.Value = descriptor;
    Require(SetFileSecurityW(path.c_str(),
        DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION,
        descriptor) != FALSE, "cannot apply fixture DACL");
}

void Run(SECURITY_INFORMATION field, bool collision)
{
    Fixture fixture;
    WCHAR volume[MAX_PATH]{};
    DWORD flags = 0;
    Require(GetVolumePathNameW(fixture.Root.c_str(), volume, _countof(volume)) &&
        GetVolumeInformationW(volume, nullptr, 0, nullptr, nullptr, &flags, nullptr, 0),
        "cannot determine fixture filesystem");
    Require((flags & FILE_PERSISTENT_ACLS) != 0,
        "BLOCKED: fixture filesystem has no persistent ACLs");
    const auto target = fixture.Root / L"archive-\u4E2D\u6587-\U0001F680.7z";
    const auto guard = fixture.Root / L"guard.txt";
    Write(target, "original");
    Write(guard, "guard");
    constexpr SECURITY_INFORMATION both = OWNER_SECURITY_INFORMATION | GROUP_SECURITY_INFORMATION;
    const auto guardSecurity = ReadSecurity(guard, both);
    SetFixtureDacl(target);
    Require(SetDifferentSid(target, field), "BLOCKED: no assignable distinct fixture owner/group SID");
    const auto originalSecurity = ReadSecurity(target, both);
    const auto expectedField = ReadSecurity(target, field);
    const auto originalId = Identity(target);
    const auto guardId = Identity(guard);
    BY_HANDLE_FILE_INFORMATION stagedId{};
    fs::path stagePath, conflictPath;
    std::wstring conflictSecurity;
    BY_HANDLE_FILE_INFORMATION conflictId{};
    {
        ArchiveMutationOriginal original;
        ArchiveMutationStage stage;
        Require(original.Open(target.c_str()) == ERROR_SUCCESS, "original open failed");
        Require(stage.CreateForTarget(target.c_str(), true) == ERROR_SUCCESS, "stage create failed");
        stagePath = stage.Path();
        {
            Handle writer;
            Require(stage.DuplicateForWriter(writer.Value) == ERROR_SUCCESS, "writer duplicate failed");
            constexpr char bytes[] = "replacement";
            DWORD written = 0;
            Require(WriteFile(writer.Value, bytes, static_cast<DWORD>(sizeof(bytes) - 1), &written, nullptr) &&
                written == sizeof(bytes) - 1, "stage write failed");
            stagedId = Identity(writer.Value);
            Require(ReadSecurity(writer.Value, field) != expectedField,
                "BLOCKED: original and stage SID are not distinct");
        }
        Require(stage.Complete() == ERROR_SUCCESS, "stage complete failed");
        if (collision)
        {
            conflictPath = stage.Path() + L".previous";
            Write(conflictPath, "foreign");
            conflictSecurity = ReadSecurity(conflictPath, both);
            conflictId = Identity(conflictPath);
        }
        const DWORD error = original.Replace(stage);
        Require(collision ? error != ERROR_SUCCESS : error == ERROR_SUCCESS, "unexpected publication result");
        Require(!original.NeedsRecovery(), "unexpected recovery obligation");
        Require(stage.Close() == ERROR_SUCCESS, "stage close failed");
    }

    Inventory expected{{target.filename().wstring(), collision ? "original" : "replacement"},
        {guard.filename().wstring(), "guard"}};
    Require(SameIdentity(guardId, Identity(guard)), "guard identity changed");
    Require(ReadSecurity(guard, both) == guardSecurity, "guard owner/group changed");
    Require(SameIdentity(Identity(target), collision ? originalId : stagedId), "target identity differs");
    if (collision)
    {
        expected.emplace(stagePath.filename().wstring(), "replacement");
        expected.emplace(conflictPath.filename().wstring(), "foreign");
        Require(SameIdentity(stagedId, Identity(stagePath)), "stage identity changed");
        Require(SameIdentity(conflictId, Identity(conflictPath)), "foreign identity changed");
        Require(ReadSecurity(conflictPath, both) == conflictSecurity, "foreign owner/group changed");
    }
    Require(ReadInventory(fixture.Root) == expected, "final inventory or bytes differ");
    Require(ReadSecurity(target, both) == originalSecurity, "archive owner/group was not preserved");
}
}

int main(int argc, char** argv)
{
    const bool groupOnly = argc == 2 && std::string(argv[1]) == "--group";
    if (argc != 1 && !groupOnly)
    {
        std::fprintf(stderr, "Usage: archive_mutation_owner_group [--group]\n");
        return 2;
    }
    bool passed = true;
    for (const auto field : {GROUP_SECURITY_INFORMATION, OWNER_SECURITY_INFORMATION})
    {
        if (groupOnly && field == OWNER_SECURITY_INFORMATION)
            continue; // Distinct-owner cases remain mandatory in the separate privileged gate.
        for (const bool collision : {true, false})
        {
            const char* name = field == GROUP_SECURITY_INFORMATION ? "group" : "owner";
            try
            {
                Run(field, collision);
                std::printf("PASS: archive %s (%s).\n", name, collision ? "collision" : "replacement");
            }
            catch (const std::exception& error)
            {
                std::fprintf(stderr, "%s (%s): %s\n", name,
                    collision ? "collision" : "replacement", error.what());
                passed = false;
            }
        }
    }
    return passed ? 0 : 1;
}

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
            const auto candidate = parent / (L"OpenSal-MutationAuditSacl-" +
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

// The standalone test enables an already-assigned audit privilege only
// around independent fixture operations, never around product publication.
class AuditPrivilege
{
    Handle Token;
    TOKEN_PRIVILEGES Previous{};
    bool Active = false;

public:
    AuditPrivilege()
    {
        Require(OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY | TOKEN_ADJUST_PRIVILEGES,
            &Token.Value) != FALSE, "BLOCKED: cannot open test token");
        TOKEN_PRIVILEGES requested{};
        requested.PrivilegeCount = 1;
        Require(LookupPrivilegeValueW(nullptr, L"SeSecurityPrivilege",
            &requested.Privileges[0].Luid) != FALSE, "cannot resolve audit privilege");
        requested.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
        DWORD previousSize = 0;
        SetLastError(ERROR_SUCCESS);
        const BOOL adjusted = AdjustTokenPrivileges(Token.Value, FALSE, &requested,
            static_cast<DWORD>(sizeof(Previous)), &Previous, &previousSize);
        const DWORD error = GetLastError();
        Require(adjusted != FALSE && error == ERROR_SUCCESS,
            "BLOCKED: SeSecurityPrivilege is not available in test token");
        Active = true;
    }
    AuditPrivilege(const AuditPrivilege&) = delete;
    AuditPrivilege& operator=(const AuditPrivilege&) = delete;
    ~AuditPrivilege()
    {
        if (Active)
            AdjustTokenPrivileges(Token.Value, FALSE, &Previous, 0, nullptr, nullptr);
    }

    void Restore()
    {
        SetLastError(ERROR_SUCCESS);
        const BOOL adjusted = AdjustTokenPrivileges(Token.Value, FALSE, &Previous,
            0, nullptr, nullptr);
        const DWORD error = GetLastError();
        Require(adjusted != FALSE && error == ERROR_SUCCESS, "cannot restore test token");
        Active = false;
    }
};

using Audit = std::vector<std::vector<BYTE>>;

Audit ReadAuditFromDescriptor(PSECURITY_DESCRIPTOR descriptor)
{
    BOOL present = FALSE, defaulted = FALSE;
    PACL acl = nullptr;
    Require(GetSecurityDescriptorSacl(descriptor, &present, &acl, &defaulted) != FALSE,
        "cannot extract audit ACL");
    Audit result;
    if (!present || !acl)
        return result;
    Require(IsValidAcl(acl) != FALSE, "invalid audit ACL");
    for (DWORD i = 0; i < acl->AceCount; ++i)
    {
        LPVOID raw = nullptr;
        Require(GetAce(acl, i, &raw) != FALSE, "cannot read audit ACE");
        const auto* header = static_cast<const ACE_HEADER*>(raw);
        if (header->AceType != SYSTEM_AUDIT_ACE_TYPE)
            continue;
        const auto* bytes = static_cast<const BYTE*>(raw);
        result.emplace_back(bytes, bytes + header->AceSize);
    }
    return result;
}

Audit ReadAudit(const fs::path& path)
{
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    LocalMemory memory;
    auto name = path.wstring();
    AuditPrivilege privilege;
    const DWORD error = GetNamedSecurityInfoW(name.data(), SE_FILE_OBJECT,
        SACL_SECURITY_INFORMATION, nullptr, nullptr, nullptr, nullptr, &descriptor);
    memory.Value = descriptor;
    privilege.Restore();
    Require(error != ERROR_ACCESS_DENIED && error != ERROR_PRIVILEGE_NOT_HELD &&
        error != ERROR_NOT_SUPPORTED, "BLOCKED: cannot read fixture audit SACL");
    Require(error == ERROR_SUCCESS && descriptor, "cannot query file audit SACL");
    return ReadAuditFromDescriptor(descriptor);
}

Audit SetFixtureAudit(const fs::path& path)
{
    // Private disposable file only. Do not change global audit policy.
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    LocalMemory memory;
    Require(ConvertStringSecurityDescriptorToSecurityDescriptorW(
        L"S:P(AU;SA;0x00000001;;;WD)(AU;FA;0x00000002;;;WD)",
        SDDL_REVISION_1, &descriptor, nullptr) != FALSE, "cannot build fixture audit SACL");
    memory.Value = descriptor;
    BOOL present = FALSE, defaulted = FALSE;
    PACL acl = nullptr;
    Require(GetSecurityDescriptorSacl(descriptor, &present, &acl, &defaulted) &&
        present && acl && IsValidAcl(acl), "invalid fixture audit ACL");
    const auto expected = ReadAuditFromDescriptor(descriptor);
    Require(expected.size() == 2, "fixture must have two audit ACEs");
    auto name = path.wstring();
    AuditPrivilege privilege;
    const DWORD error = SetNamedSecurityInfoW(name.data(), SE_FILE_OBJECT,
        SACL_SECURITY_INFORMATION | PROTECTED_SACL_SECURITY_INFORMATION,
        nullptr, nullptr, nullptr, acl);
    privilege.Restore();
    Require(error != ERROR_ACCESS_DENIED && error != ERROR_PRIVILEGE_NOT_HELD &&
        error != ERROR_NOT_SUPPORTED, "BLOCKED: fixture audit SACL cannot be assigned");
    Require(error == ERROR_SUCCESS, "cannot apply fixture audit SACL");
    return expected;
}

void Run(bool collision)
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
    const auto defaultAudit = ReadAudit(target);
    const auto guardAudit = ReadAudit(guard);
    const auto originalAudit = SetFixtureAudit(target);
    Require(ReadAudit(target) == originalAudit, "fixture audit SACL did not match requested ACEs");
    Require(originalAudit != defaultAudit && originalAudit != guardAudit,
        "BLOCKED: original audit SACL is not distinct from fresh sibling files");
    const auto originalId = Identity(target);
    const auto guardId = Identity(guard);
    BY_HANDLE_FILE_INFORMATION stagedId{};
    fs::path stagePath, conflictPath;
    Audit conflictAudit;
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
        }
        Require(stage.Complete() == ERROR_SUCCESS, "stage complete failed");
        if (collision)
        {
            conflictPath = stage.Path() + L".previous";
            Write(conflictPath, "foreign");
            conflictAudit = ReadAudit(conflictPath);
            conflictId = Identity(conflictPath);
        }
        const DWORD error = original.Replace(stage);
        Require(collision ? (error == ERROR_ALREADY_EXISTS || error == ERROR_FILE_EXISTS) :
            error == ERROR_SUCCESS, "unexpected publication result");
        Require(!original.NeedsRecovery(), "unexpected recovery obligation");
        Require(stage.Close() == ERROR_SUCCESS, "stage close failed");
    }

    Inventory expected{{target.filename().wstring(), collision ? "original" : "replacement"},
        {guard.filename().wstring(), "guard"}};
    Require(SameIdentity(guardId, Identity(guard)), "guard identity changed");
    Require(ReadAudit(guard) == guardAudit, "guard audit SACL changed");
    Require(SameIdentity(Identity(target), collision ? originalId : stagedId), "target identity differs");
    if (collision)
    {
        expected.emplace(stagePath.filename().wstring(), "replacement");
        expected.emplace(conflictPath.filename().wstring(), "foreign");
        Require(SameIdentity(stagedId, Identity(stagePath)), "stage identity changed");
        Require(ReadAudit(stagePath) == originalAudit, "stage audit SACL was not preserved before collision");
        Require(SameIdentity(conflictId, Identity(conflictPath)), "foreign identity changed");
        Require(ReadAudit(conflictPath) == conflictAudit, "foreign audit SACL changed");
    }
    Require(ReadInventory(fixture.Root) == expected, "final inventory or bytes differ");
    Require(ReadAudit(target) == originalAudit, "archive audit SACL was not preserved");
}

// The standard-token counterpart is deliberately not an audit-preservation
// claim: it verifies the real access denial and safe ordinary publication.
void RunWithoutAudit(bool collision)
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
    const auto originalId = Identity(target);
    const auto guardId = Identity(guard);

    Handle token;
    Require(OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token.Value) != FALSE,
        "cannot inspect standard test token");
    DWORD size = 0;
    Require(!GetTokenInformation(token.Value, TokenPrivileges, nullptr, 0, &size) &&
        GetLastError() == ERROR_INSUFFICIENT_BUFFER && size != 0, "cannot size token privileges");
    std::vector<BYTE> bytes(size);
    Require(GetTokenInformation(token.Value, TokenPrivileges, bytes.data(), size, &size) != FALSE,
        "cannot read token privileges");
    LUID auditLuid{};
    Require(LookupPrivilegeValueW(nullptr, L"SeSecurityPrivilege", &auditLuid) != FALSE,
        "cannot resolve audit privilege");
    const auto* privileges = reinterpret_cast<const TOKEN_PRIVILEGES*>(bytes.data());
    for (DWORD i = 0; i < privileges->PrivilegeCount; ++i)
        Require(privileges->Privileges[i].Luid.LowPart != auditLuid.LowPart ||
            privileges->Privileges[i].Luid.HighPart != auditLuid.HighPart,
            "BLOCKED: standard audit test requires a child without SeSecurityPrivilege");

    auto name = target.wstring();
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    LocalMemory memory;
    const DWORD denied = GetNamedSecurityInfoW(name.data(), SE_FILE_OBJECT,
        SACL_SECURITY_INFORMATION, nullptr, nullptr, nullptr, nullptr, &descriptor);
    memory.Value = descriptor;
    Require(denied == ERROR_ACCESS_DENIED || denied == ERROR_PRIVILEGE_NOT_HELD,
        "audit SACL access was not denied without its privilege");

    fs::path stagePath, conflictPath;
    BY_HANDLE_FILE_INFORMATION stagedId{}, conflictId{};
    {
        ArchiveMutationOriginal original;
        ArchiveMutationStage stage;
        Require(original.Open(target.c_str()) == ERROR_SUCCESS, "standard original open failed");
        Require(stage.CreateForTarget(target.c_str(), true) == ERROR_SUCCESS, "standard stage create failed");
        stagePath = stage.Path();
        {
            Handle writer;
            Require(stage.DuplicateForWriter(writer.Value) == ERROR_SUCCESS, "writer duplicate failed");
            constexpr char replacement[] = "replacement";
            DWORD written = 0;
            Require(WriteFile(writer.Value, replacement, static_cast<DWORD>(sizeof(replacement) - 1),
                &written, nullptr) && written == sizeof(replacement) - 1, "stage write failed");
            stagedId = Identity(writer.Value);
        }
        Require(stage.Complete() == ERROR_SUCCESS, "stage complete failed");
        if (collision)
        {
            conflictPath = stage.Path() + L".previous";
            Write(conflictPath, "foreign");
            conflictId = Identity(conflictPath);
        }
        const DWORD error = original.Replace(stage);
        Require(collision ? (error == ERROR_ALREADY_EXISTS || error == ERROR_FILE_EXISTS) :
            error == ERROR_SUCCESS, "unexpected standard publication result");
        Require(!original.NeedsRecovery(), "unexpected recovery obligation");
        Require(stage.Close() == ERROR_SUCCESS, "stage close failed");
    }
    Inventory expected{{target.filename().wstring(), collision ? "original" : "replacement"},
        {guard.filename().wstring(), "guard"}};
    Require(SameIdentity(guardId, Identity(guard)), "guard identity changed");
    Require(SameIdentity(Identity(target), collision ? originalId : stagedId), "target identity differs");
    if (collision)
    {
        expected.emplace(stagePath.filename().wstring(), "replacement");
        expected.emplace(conflictPath.filename().wstring(), "foreign");
        Require(SameIdentity(stagedId, Identity(stagePath)), "stage identity changed");
        Require(SameIdentity(conflictId, Identity(conflictPath)), "foreign identity changed");
    }
    Require(ReadInventory(fixture.Root) == expected, "final inventory or bytes differ");
}
}

int main(int argc, char** argv)
{
    const bool withoutAudit = argc == 2 && std::string(argv[1]) == "--without-audit";
    if (argc != 1 && !withoutAudit)
    {
        std::fprintf(stderr, "Usage: archive_mutation_audit_sacl [--without-audit]\n");
        return 2;
    }
    bool passed = true;
    for (const bool collision : {true, false})
    {
        try
        {
            if (withoutAudit)
            {
                RunWithoutAudit(collision);
                std::printf("PASS: archive audit access denied; standard publication (%s).\n",
                    collision ? "collision" : "replacement");
            }
            else
            {
                Run(collision);
                std::printf("PASS: archive audit SACL (%s).\n", collision ? "collision" : "replacement");
            }
        }
        catch (const std::exception& error)
        {
            std::fprintf(stderr, "audit SACL (%s): %s\n",
                collision ? "collision" : "replacement", error.what());
            passed = false;
        }
    }
    return passed ? 0 : 1;
}

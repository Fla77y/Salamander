// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <windows.h>
#include <aclapi.h>
#include <cstring>
#ifdef SALAMANDER_MUTATION_DACL_DIAGNOSTICS
#include <cstdio>
#endif

// The standalone native tests include the same implementation as the plugin.
#pragma comment(lib, "advapi32.lib")

namespace Salamander
{
namespace MutationDaclDetail
{
class Dacl
{
    PSECURITY_DESCRIPTOR Descriptor = nullptr;

public:
    PACL Acl = nullptr;
    SECURITY_DESCRIPTOR_CONTROL Control{};

    Dacl() = default;
    Dacl(const Dacl&) = delete;
    Dacl& operator=(const Dacl&) = delete;
    ~Dacl() { if (Descriptor) LocalFree(Descriptor); }

    // SetSecurityInfo converts old-style DACLs to the automatic inheritance
    // model, even on a protected file. For a descriptor without that flag,
    // use the lower-level native operation on the same retained handle.
    // Resolve at runtime; if unavailable or rejected, fail before publication.
    DWORD ApplyWithoutAutoInheritance(HANDLE file) const noexcept
    {
        const HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
        if (!ntdll)
            return GetLastError();
        const FARPROC setProc = GetProcAddress(ntdll, "NtSetSecurityObject");
        const FARPROC errorProc = GetProcAddress(ntdll, "RtlNtStatusToDosError");
        if (!setProc || !errorProc)
            return ERROR_PROC_NOT_FOUND;

        using SetSecurity = LONG (NTAPI*)(HANDLE, SECURITY_INFORMATION, PSECURITY_DESCRIPTOR);
        using ConvertStatus = ULONG (NTAPI*)(LONG);
        SetSecurity setSecurity = nullptr;
        ConvertStatus convertStatus = nullptr;
        static_assert(sizeof(setSecurity) == sizeof(setProc), "Unexpected native function pointer size");
        static_assert(sizeof(convertStatus) == sizeof(errorProc), "Unexpected native function pointer size");
        // GetProcAddress returns an untyped function pointer; copy its
        // representation to the exact Windows ABI signatures (x86/x64).
        memcpy(&setSecurity, &setProc, sizeof(setSecurity));
        memcpy(&convertStatus, &errorProc, sizeof(convertStatus));

        // The descriptor carries the protection bit. Request only the
        // DACL; never change owner, group, SACL or request extra privileges.
        const LONG status = setSecurity(file, DACL_SECURITY_INFORMATION, Descriptor);
        if (status == 0)
            return ERROR_SUCCESS;
        const DWORD error = convertStatus(status);
        return error != ERROR_SUCCESS ? error : ERROR_INVALID_DATA;
    }

    DWORD Read(HANDLE file) noexcept
    {
        const DWORD error = GetSecurityInfo(file, SE_FILE_OBJECT,
            DACL_SECURITY_INFORMATION, nullptr, nullptr, nullptr, nullptr, &Descriptor);
        if (error != ERROR_SUCCESS)
            return error;

        BOOL present = FALSE, defaulted = FALSE;
        DWORD revision = 0;
        if (!GetSecurityDescriptorDacl(Descriptor, &present, &Acl, &defaulted) ||
            !GetSecurityDescriptorControl(Descriptor, &Control, &revision))
            return GetLastError();
        // An absent DACL must not accidentally become a permissive NULL
        // DACL. A present NULL DACL is distinct from an empty ACL.
        if (!present || (Acl && !IsValidAcl(Acl)))
            return ERROR_INVALID_DATA;
        return ERROR_SUCCESS;
    }
};

// The descriptor owns the two SID pointers returned by GetSecurityInfo.
class OwnerGroup
{
    PSECURITY_DESCRIPTOR Descriptor = nullptr;

public:
    PSID Owner = nullptr;
    PSID Group = nullptr;

    OwnerGroup() = default;
    OwnerGroup(const OwnerGroup&) = delete;
    OwnerGroup& operator=(const OwnerGroup&) = delete;
    ~OwnerGroup() { if (Descriptor) LocalFree(Descriptor); }

    DWORD Read(HANDLE file) noexcept
    {
        const DWORD error = GetSecurityInfo(file, SE_FILE_OBJECT,
            OWNER_SECURITY_INFORMATION | GROUP_SECURITY_INFORMATION,
            &Owner, &Group, nullptr, nullptr, &Descriptor);
        if (error != ERROR_SUCCESS)
            return error;
        if (!Owner || !Group || !IsValidSid(Owner) || !IsValidSid(Group))
            return ERROR_INVALID_DATA;
        return ERROR_SUCCESS;
    }

    bool Equal(const OwnerGroup& other) const noexcept
    {
        return EqualSid(Owner, other.Owner) && EqualSid(Group, other.Group);
    }

    DWORD ApplyTo(HANDLE file, const OwnerGroup& current) const noexcept
    {
        // Do not request assignment of an already matching SID: even the
        // existing owner might not be assignable by the current token.
        SECURITY_INFORMATION fields = 0;
        if (!EqualSid(Owner, current.Owner))
            fields |= OWNER_SECURITY_INFORMATION;
        if (!EqualSid(Group, current.Group))
            fields |= GROUP_SECURITY_INFORMATION;
        if (!fields)
            return ERROR_SUCCESS;
        return SetSecurityInfo(file, SE_FILE_OBJECT, fields,
            (fields & OWNER_SECURITY_INFORMATION) ? Owner : nullptr,
            (fields & GROUP_SECURITY_INFORMATION) ? Group : nullptr,
            nullptr, nullptr);
    }
};

inline DWORD Trace(const char* operation, DWORD error, const Dacl* dacl) noexcept;

// Only the current thread may temporarily use an already assigned audit
// privilege. Never enable it in the shared process token or request elevation.
class AuditHandle
{
public:
    HANDLE Value = nullptr;
    AuditHandle() = default;
    AuditHandle(const AuditHandle&) = delete;
    AuditHandle& operator=(const AuditHandle&) = delete;
    ~AuditHandle() { if (Value && Value != INVALID_HANDLE_VALUE) CloseHandle(Value); }
};

class AuditPrivilege
{
    AuditHandle PreviousThread;
    AuditHandle Token;
    TOKEN_PRIVILEGES PreviousPrivileges{};
    bool Installed = false;

public:
    AuditPrivilege() = default;
    AuditPrivilege(const AuditPrivilege&) = delete;
    AuditPrivilege& operator=(const AuditPrivilege&) = delete;
    ~AuditPrivilege() { if (Installed) Restore(); }

    DWORD Enable(bool& available) noexcept
    {
        available = false;
        AuditHandle process;
        HANDLE effective = nullptr;
        if (OpenThreadToken(GetCurrentThread(), TOKEN_QUERY | TOKEN_DUPLICATE |
                TOKEN_IMPERSONATE, TRUE, &PreviousThread.Value))
        {
            SECURITY_IMPERSONATION_LEVEL level{};
            DWORD returned = 0;
            if (!GetTokenInformation(PreviousThread.Value, TokenImpersonationLevel,
                &level, sizeof(level), &returned))
                return GetLastError();
            if (level < SecurityImpersonation)
                return ERROR_BAD_IMPERSONATION_LEVEL;
            effective = PreviousThread.Value;
        }
        else
        {
            const DWORD error = GetLastError();
            if (error != ERROR_NO_TOKEN)
                return error;
            PreviousThread.Value = nullptr;
            if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY | TOKEN_DUPLICATE,
                &process.Value))
                return GetLastError();
            effective = process.Value;
        }

        if (!DuplicateTokenEx(effective, TOKEN_QUERY | TOKEN_ADJUST_PRIVILEGES |
                TOKEN_IMPERSONATE, nullptr, SecurityImpersonation,
                TokenImpersonation, &Token.Value))
            return GetLastError();

        TOKEN_PRIVILEGES requested{};
        requested.PrivilegeCount = 1;
        if (!LookupPrivilegeValueW(nullptr, L"SeSecurityPrivilege",
                &requested.Privileges[0].Luid))
            return GetLastError();
        requested.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
        DWORD returned = 0;
        SetLastError(ERROR_SUCCESS);
        const BOOL adjusted = AdjustTokenPrivileges(Token.Value, FALSE, &requested,
            sizeof(PreviousPrivileges), &PreviousPrivileges, &returned);
        const DWORD error = GetLastError();
        if (!adjusted)
            return error != ERROR_SUCCESS ? error : ERROR_INVALID_DATA;
        if (error == ERROR_NOT_ALL_ASSIGNED)
            return ERROR_SUCCESS; // retain the existing unprivileged contract
        if (error != ERROR_SUCCESS)
            return error;
        if (!SetThreadToken(nullptr, Token.Value))
            return GetLastError();
        Installed = true;
        available = true;
        return ERROR_SUCCESS;
    }

    DWORD Restore() noexcept
    {
        if (!Installed)
            return ERROR_SUCCESS;
        // Restore the exact previous thread identity, or remove our
        // impersonation if the caller was using its process token.
        if (SetThreadToken(nullptr, PreviousThread.Value))
        {
            Installed = false;
            return ERROR_SUCCESS;
        }
        const DWORD error = GetLastError();
        // On restoration failure remove our privilege change before retrying.
        AdjustTokenPrivileges(Token.Value, FALSE, &PreviousPrivileges, 0, nullptr, nullptr);
        if (SetThreadToken(nullptr, PreviousThread.Value))
            Installed = false;
        return error != ERROR_SUCCESS ? error : ERROR_INVALID_DATA;
    }
};

// Query and set only the audit part of the SACL; the mandatory label has
// its own independent read/write/verification contract below.
class AuditSacl
{
    PSECURITY_DESCRIPTOR Descriptor = nullptr;
    PACL Acl = nullptr;
    SECURITY_DESCRIPTOR_CONTROL Control{};

    DWORD Count() const noexcept { return Acl ? Acl->AceCount : 0u; }

public:
    AuditSacl() = default;
    AuditSacl(const AuditSacl&) = delete;
    AuditSacl& operator=(const AuditSacl&) = delete;
    ~AuditSacl() { if (Descriptor) LocalFree(Descriptor); }

    DWORD Read(HANDLE file) noexcept
    {
        const DWORD error = GetSecurityInfo(file, SE_FILE_OBJECT,
            SACL_SECURITY_INFORMATION, nullptr, nullptr, nullptr, nullptr, &Descriptor);
        if (error != ERROR_SUCCESS)
            return error;
        if (!Descriptor)
            return ERROR_INVALID_DATA;
        BOOL present = FALSE, defaulted = FALSE;
        DWORD revision = 0;
        if (!GetSecurityDescriptorSacl(Descriptor, &present, &Acl, &defaulted) ||
            !GetSecurityDescriptorControl(Descriptor, &Control, &revision))
            return GetLastError();
        if (!present)
            Acl = nullptr;
        if (Acl && !IsValidAcl(Acl))
            return ERROR_INVALID_DATA;
        // Refuse to rewrite an unrecognised SACL component in this step.
        for (DWORD i = 0; i < Count(); ++i)
        {
            LPVOID raw = nullptr;
            if (!GetAce(Acl, i, &raw))
                return GetLastError();
            const BYTE type = static_cast<const ACE_HEADER*>(raw)->AceType;
            if (type != SYSTEM_AUDIT_ACE_TYPE && type != SYSTEM_AUDIT_OBJECT_ACE_TYPE &&
                type != SYSTEM_AUDIT_CALLBACK_ACE_TYPE && type != SYSTEM_AUDIT_CALLBACK_OBJECT_ACE_TYPE)
                return ERROR_NOT_SUPPORTED;
        }
        return ERROR_SUCCESS;
    }

    bool Equal(const AuditSacl& other) const noexcept
    {
#ifdef SALAMANDER_MUTATION_DACL_DIAGNOSTICS
        std::fprintf(stderr,
            "SACL: compare control=0x%04X/0x%04X revision=%u/%u aces=%lu/%lu\n",
            static_cast<unsigned>(Control), static_cast<unsigned>(other.Control),
            Acl ? static_cast<unsigned>(Acl->AclRevision) : 0u,
            other.Acl ? static_cast<unsigned>(other.Acl->AclRevision) : 0u,
            static_cast<unsigned long>(Count()), static_cast<unsigned long>(other.Count()));
#endif
        if ((Control & SE_SACL_PROTECTED) != (other.Control & SE_SACL_PROTECTED) ||
            Count() != other.Count())
            return false;
        if (Count() && Acl->AclRevision != other.Acl->AclRevision)
            return false;
        for (DWORD i = 0; i < Count(); ++i)
        {
            LPVOID left = nullptr, right = nullptr;
            if (!GetAce(Acl, i, &left) || !GetAce(other.Acl, i, &right))
                return false;
            const auto* l = static_cast<const ACE_HEADER*>(left);
            const auto* r = static_cast<const ACE_HEADER*>(right);
            if (l->AceSize != r->AceSize || memcmp(left, right, l->AceSize) != 0)
                return false;
        }
        return true;
    }

    DWORD ApplyTo(HANDLE file, const AuditSacl& current) const noexcept
    {
        if (Equal(current))
            return ERROR_SUCCESS;
        ACL empty{};
        PACL audit = Acl;
        if (!Count())
        {
            if (!InitializeAcl(&empty, sizeof(empty), ACL_REVISION))
                return GetLastError();
            audit = &empty;
        }
        const SECURITY_INFORMATION protection = (Control & SE_SACL_PROTECTED) ?
            PROTECTED_SACL_SECURITY_INFORMATION : UNPROTECTED_SACL_SECURITY_INFORMATION;
        return SetSecurityInfo(file, SE_FILE_OBJECT, SACL_SECURITY_INFORMATION | protection,
            nullptr, nullptr, nullptr, audit);
    }
};

inline DWORD OpenAuditHandle(HANDLE file, AuditHandle& audit) noexcept
{
    // ReOpenFile operates on the retained object, never on a path. Request
    // metadata-only access, not data access that conflicts with stage sharing.
    audit.Value = ReOpenFile(file, ACCESS_SYSTEM_SECURITY | FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, FILE_FLAG_OPEN_REPARSE_POINT);
    if (audit.Value == INVALID_HANDLE_VALUE)
        return GetLastError();
    BY_HANDLE_FILE_INFORMATION before{}, reopened{};
    if (!GetFileInformationByHandle(file, &before) ||
        !GetFileInformationByHandle(audit.Value, &reopened))
        return GetLastError();
    if (before.dwVolumeSerialNumber != reopened.dwVolumeSerialNumber ||
        before.nFileIndexHigh != reopened.nFileIndexHigh ||
        before.nFileIndexLow != reopened.nFileIndexLow)
        return ERROR_INVALID_DATA;
    return ERROR_SUCCESS;
}

inline DWORD PreserveAuditSacl(HANDLE original, HANDLE staging) noexcept
{
    AuditPrivilege privilege;
    bool available = false;
    DWORD error = Trace("audit enable privilege", privilege.Enable(available), nullptr);
    Trace("audit privilege available", available ? ERROR_SUCCESS : ERROR_PRIVILEGE_NOT_HELD, nullptr);
    if (error != ERROR_SUCCESS || !available)
        return error;

    // Close both security-only handles before restoring the thread token.
    error = [&]() noexcept -> DWORD {
        AuditHandle sourceHandle, stageHandle;
        DWORD result = Trace("audit reopen original", OpenAuditHandle(original, sourceHandle), nullptr);
        if (result != ERROR_SUCCESS)
            return result;
        result = Trace("audit reopen stage", OpenAuditHandle(staging, stageHandle), nullptr);
        if (result != ERROR_SUCCESS)
            return result;
        AuditSacl source, stage;
        result = Trace("audit read original", source.Read(sourceHandle.Value), nullptr);
        if (result != ERROR_SUCCESS)
            return result;
        result = Trace("audit read stage", stage.Read(stageHandle.Value), nullptr);
        if (result != ERROR_SUCCESS)
            return result;
        result = Trace("audit set stage", source.ApplyTo(stageHandle.Value, stage), nullptr);
        if (result != ERROR_SUCCESS)
            return result;
        AuditSacl actual, sourceAfter;
        result = Trace("audit read stage after", actual.Read(stageHandle.Value), nullptr);
        if (result != ERROR_SUCCESS)
            return result;
        result = Trace("audit read original after", sourceAfter.Read(sourceHandle.Value), nullptr);
        if (result != ERROR_SUCCESS)
            return result;
        const bool stageEqual = source.Equal(actual);
        const bool originalEqual = source.Equal(sourceAfter);
        Trace("audit compare stage", stageEqual ? ERROR_SUCCESS : ERROR_INVALID_DATA, nullptr);
        Trace("audit compare original", originalEqual ? ERROR_SUCCESS : ERROR_INVALID_DATA, nullptr);
        return stageEqual && originalEqual ? ERROR_SUCCESS : ERROR_INVALID_DATA;
    }();
    const DWORD restore = Trace("audit restore thread token", privilege.Restore(), nullptr);
    return restore != ERROR_SUCCESS ? restore : error;
}

// LABEL_SECURITY_INFORMATION selects only mandatory integrity label ACEs.
// READ_CONTROL and WRITE_OWNER are already held by replacement handles;
// this class does not read/write audit ACEs or enable privileges.
class MandatoryLabel
{
    PSECURITY_DESCRIPTOR Descriptor = nullptr;
    PACL Acl = nullptr;

    DWORD Count() const noexcept { return Acl ? Acl->AceCount : 0u; }

public:
    MandatoryLabel() = default;
    MandatoryLabel(const MandatoryLabel&) = delete;
    MandatoryLabel& operator=(const MandatoryLabel&) = delete;
    ~MandatoryLabel() { if (Descriptor) LocalFree(Descriptor); }

    DWORD Read(HANDLE file) noexcept
    {
        const DWORD error = GetSecurityInfo(file, SE_FILE_OBJECT,
            LABEL_SECURITY_INFORMATION, nullptr, nullptr, nullptr, nullptr, &Descriptor);
        if (error != ERROR_SUCCESS)
            return error;
        if (!Descriptor)
            return ERROR_INVALID_DATA;

        BOOL present = FALSE, defaulted = FALSE;
        if (!GetSecurityDescriptorSacl(Descriptor, &present, &Acl, &defaulted))
            return GetLastError();
        if (!present)
            Acl = nullptr;
        if (Acl && !IsValidAcl(Acl))
            return ERROR_INVALID_DATA;

        // Only pass label ACEs to SetSecurityInfo. An unexpected ACE type
        // is not authority to change other security information.
        for (DWORD i = 0; i < Count(); ++i)
        {
            LPVOID raw = nullptr;
            if (!GetAce(Acl, i, &raw))
                return GetLastError();
            if (static_cast<const ACE_HEADER*>(raw)->AceType != SYSTEM_MANDATORY_LABEL_ACE_TYPE)
                return ERROR_INVALID_DATA;
        }
        return ERROR_SUCCESS;
    }

    bool Equal(const MandatoryLabel& other) const noexcept
    {
        // Absence of label ACEs is distinct from an explicit medium label.
        // Ignore the container representation of an empty label list.
        if (Count() != other.Count())
            return false;
        for (DWORD i = 0; i < Count(); ++i)
        {
            LPVOID left = nullptr, right = nullptr;
            if (!GetAce(Acl, i, &left) || !GetAce(other.Acl, i, &right))
                return false;
            const auto* l = static_cast<const ACE_HEADER*>(left);
            const auto* r = static_cast<const ACE_HEADER*>(right);
            if (l->AceSize != r->AceSize || memcmp(left, right, l->AceSize) != 0)
                return false;
        }
        return true;
    }

    DWORD ApplyTo(HANDLE file, const MandatoryLabel& current) const noexcept
    {
        if (Equal(current))
            return ERROR_SUCCESS;

        // Explicit empty label ACL for a source without label ACEs.
        // Never set SACL_SECURITY_INFORMATION or SACL protection flags.
        ACL empty{};
        PACL label = Acl;
        if (!Count())
        {
            if (!InitializeAcl(&empty, sizeof(empty), ACL_REVISION))
                return GetLastError();
            label = &empty;
        }
        return SetSecurityInfo(file, SE_FILE_OBJECT, LABEL_SECURITY_INFORMATION,
            nullptr, nullptr, nullptr, label);
    }
};

// Opt-in native diagnostic, without changing the publication contract.
// Do not emit SID values, paths or ACL contents.
inline DWORD Trace(const char* operation, DWORD error, const Dacl* dacl = nullptr) noexcept
{
#ifdef SALAMANDER_MUTATION_DACL_DIAGNOSTICS
    std::fprintf(stderr, "DACL: %s result=%lu", operation, static_cast<unsigned long>(error));
    if (error == ERROR_SUCCESS && dacl)
    {
        std::fprintf(stderr, " control=0x%04X revision=%u aces=%u null=%u",
            static_cast<unsigned>(dacl->Control),
            dacl->Acl ? static_cast<unsigned>(dacl->Acl->AclRevision) : 0u,
            dacl->Acl ? static_cast<unsigned>(dacl->Acl->AceCount) : 0u,
            dacl->Acl ? 0u : 1u);
    }
    std::fputc('\n', stderr);
#else
    (void)operation;
    (void)dacl;
#endif
    return error;
}

// Compare ordered ACEs, including type, flags, access masks, SID and any
// additional ACE data. Ignore unused space and padding in the ACL container.
inline bool Equal(const Dacl& a, const Dacl& b) noexcept
{
    constexpr SECURITY_DESCRIPTOR_CONTROL flags = SE_DACL_PROTECTED | SE_DACL_AUTO_INHERITED;
    if ((a.Control & flags) != (b.Control & flags))
        return false;
    if (!a.Acl || !b.Acl)
        return a.Acl == b.Acl;
    if (a.Acl->AclRevision != b.Acl->AclRevision || a.Acl->AceCount != b.Acl->AceCount)
        return false;
    for (DWORD i = 0; i < a.Acl->AceCount; ++i)
    {
        LPVOID left = nullptr, right = nullptr;
        if (!GetAce(a.Acl, i, &left) || !GetAce(b.Acl, i, &right))
            return false;
        const auto* l = static_cast<const ACE_HEADER*>(left);
        const auto* r = static_cast<const ACE_HEADER*>(right);
        if (l->AceSize != r->AceSize || memcmp(left, right, l->AceSize) != 0)
            return false;
    }
    return true;
}
} // namespace MutationDaclDetail

// Work exclusively on retained file objects, after encoding/ADS copying
// and before publication. Assign owner/group, restore the DACL and mandatory
// label and, when accessible, audit ACEs; verify before publication.
inline DWORD PreserveArchiveSecurity(HANDLE original, HANDLE staging) noexcept
{
    using namespace MutationDaclDetail;
    DWORD flags = 0;
    if (!GetVolumeInformationByHandleW(original, nullptr, 0, nullptr, nullptr,
        &flags, nullptr, 0))
        return Trace("volume query", GetLastError());
    if (!(flags & FILE_PERSISTENT_ACLS))
        return ERROR_SUCCESS;

    OwnerGroup sourceIds, stageIds;
    DWORD error = Trace("read original owner/group", sourceIds.Read(original));
    if (error != ERROR_SUCCESS)
        return error;
    error = Trace("read stage owner/group", stageIds.Read(staging));
    if (error != ERROR_SUCCESS)
        return error;

    MandatoryLabel sourceLabel;
    error = Trace("read original label", sourceLabel.Read(original));
    if (error != ERROR_SUCCESS)
        return error;

    Dacl source, stage;
    error = Trace("read original", source.Read(original), &source);
    if (error != ERROR_SUCCESS)
        return error;

    error = Trace("set stage owner/group", sourceIds.ApplyTo(staging, stageIds));
    if (error != ERROR_SUCCESS)
        return error;
    error = Trace("read stage before", stage.Read(staging), &stage);
    if (error != ERROR_SUCCESS)
        return error;

    // Avoid changing inheritance metadata or asking the filesystem to
    // rewrite an ACL that is already identical.
    if (!Equal(source, stage))
    {
        if (!(source.Control & SE_DACL_AUTO_INHERITED))
        {
            error = source.ApplyWithoutAutoInheritance(staging);
            Trace("NtSetSecurityObject", error);
        }
        else
        {
            const SECURITY_INFORMATION protection = (source.Control & SE_DACL_PROTECTED) ?
                PROTECTED_DACL_SECURITY_INFORMATION : UNPROTECTED_DACL_SECURITY_INFORMATION;
            error = SetSecurityInfo(staging, SE_FILE_OBJECT,
                DACL_SECURITY_INFORMATION | protection, nullptr, nullptr, source.Acl, nullptr);
            Trace("SetSecurityInfo", error);
        }
        if (error != ERROR_SUCCESS)
            return error;
    }

    // Read the stage label after owner/group and DACL assignment, then
    // change only this field if necessary.
    MandatoryLabel stageLabel;
    error = Trace("read stage label", stageLabel.Read(staging));
    if (error != ERROR_SUCCESS)
        return error;
    error = Trace("set stage label", sourceLabel.ApplyTo(staging, stageLabel));
    if (error != ERROR_SUCCESS)
        return error;

    error = Trace("preserve audit SACL", PreserveAuditSacl(original, staging));
    if (error != ERROR_SUCCESS)
        return error;

    // Some filesystems recalculate inherited ACEs when applying a DACL.
    // Refuse to publish if that changes the actual ordered ACL or protection.
    // This also detects observed source changes, but is not a security lock.
    Dacl actual, sourceAfter;
    error = Trace("read stage after", actual.Read(staging), &actual);
    if (error != ERROR_SUCCESS)
        return error;
    error = Trace("read original after", sourceAfter.Read(original), &sourceAfter);
    if (error != ERROR_SUCCESS)
        return error;
    const bool sourceEqual = Equal(source, sourceAfter);
    const bool stageEqual = Equal(source, actual);
    Trace("compare original", sourceEqual ? ERROR_SUCCESS : ERROR_INVALID_DATA);
    Trace("compare stage", stageEqual ? ERROR_SUCCESS : ERROR_INVALID_DATA);
    if (!sourceEqual || !stageEqual)
        return ERROR_INVALID_DATA;

    OwnerGroup actualIds, sourceAfterIds;
    error = Trace("read stage owner/group after", actualIds.Read(staging));
    if (error != ERROR_SUCCESS)
        return error;
    error = Trace("read original owner/group after", sourceAfterIds.Read(original));
    if (error != ERROR_SUCCESS)
        return error;
    const bool idsEqual = sourceIds.Equal(actualIds) && sourceIds.Equal(sourceAfterIds);
    if (!idsEqual)
        return Trace("compare owner/group", ERROR_INVALID_DATA);
    Trace("compare owner/group", ERROR_SUCCESS);

    MandatoryLabel actualLabel, sourceAfterLabel;
    error = Trace("read stage label after", actualLabel.Read(staging));
    if (error != ERROR_SUCCESS)
        return error;
    error = Trace("read original label after", sourceAfterLabel.Read(original));
    if (error != ERROR_SUCCESS)
        return error;
    const bool labelsEqual = sourceLabel.Equal(actualLabel) && sourceLabel.Equal(sourceAfterLabel);
    return Trace("compare label", labelsEqual ? ERROR_SUCCESS : ERROR_INVALID_DATA);
}
} // namespace Salamander

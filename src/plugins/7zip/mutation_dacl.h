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
// and before publication. Assign owner/group before restoring the DACL,
// then verify all three. No privilege changes or SACL writes.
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
    return Trace("compare owner/group", idsEqual ? ERROR_SUCCESS : ERROR_INVALID_DATA);
}
} // namespace Salamander

// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "worker_copy_paths.h"
#include <Aclapi.h>

namespace Salamander
{
namespace WorkerCopyIo
{
// The legacy copy helpers run on one worker thread, including retry callbacks.
// This explicit scope binds their non-path tokens to the owning script's W
// identities. Unknown tokens NEVER fall back to A APIs inside a W operation.
inline thread_local WorkerCopyPaths* Current = nullptr;

class Scope
{
public:
    explicit Scope(WorkerCopyPaths* paths) : Previous(Current) { Current = paths; }
    ~Scope() { Current = Previous; }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;

private:
    WorkerCopyPaths* Previous;
};

inline bool SameIdentity(const BY_HANDLE_FILE_INFORMATION& first, const BY_HANDLE_FILE_INFORMATION& second)
{
    return first.dwVolumeSerialNumber == second.dwVolumeSerialNumber &&
        first.nFileIndexHigh == second.nFileIndexHigh && first.nFileIndexLow == second.nFileIndexLow;
}

inline HANDLE CreateNewAlternateStream(const wchar_t* streamPath)
{
    HANDLE stream = CreateFileW(streamPath, GENERIC_WRITE, 0, nullptr, CREATE_NEW,
        FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (stream != INVALID_HANDLE_VALUE || GetLastError() != ERROR_FILE_EXISTS)
        return stream;

    // CREATE_NEW may report the existing base file even when the named
    // stream is absent. OPEN_ALWAYS distinguishes creation from opening
    // without truncating anything or racing a separate existence check.
    stream = CreateFileW(streamPath, GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
        FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    const DWORD openError = GetLastError();
    if (stream == INVALID_HANDLE_VALUE || openError == ERROR_SUCCESS)
        return stream;

    CloseHandle(stream);
    SetLastError(openError == ERROR_ALREADY_EXISTS ? ERROR_FILE_EXISTS : openError);
    return INVALID_HANDLE_VALUE;
}

inline bool BeforeTargetMutation(const char* token, const wchar_t* path)
{
    if (Current->TargetToken != token)
    {
        SetLastError(ERROR_ACCESS_DENIED); // a copy may never mutate its source
        return false;
    }
    const DWORD attributes = GetFileAttributesW(path);
    if (attributes == INVALID_FILE_ATTRIBUTES)
    {
        const DWORD error = GetLastError();
        if (Current->CaptureTargetIdentity && Current->HasTargetIdentity)
        {
            SetLastError(ERROR_FILE_INVALID); // an owned F6 target disappeared
            return false;
        }
        return error == ERROR_FILE_NOT_FOUND; // other uncertainty is not absence
    }
    if ((attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0)
    {
        SetLastError(ERROR_REPARSE_TAG_INVALID);
        return false;
    }
    if ((Current->CaptureTargetIdentity || Current->DirectoryMoveParent != nullptr) &&
        !Current->HasTargetIdentity)
    {
        SetLastError(ERROR_FILE_EXISTS);
        return false; // a no-overwrite move may mutate only files it has created
    }
    if (!Current->HasSourceIdentity &&
        !(Current->CaptureTargetIdentity && Current->HasTargetIdentity))
        return true;
    HANDLE check = CreateFileW(path, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (check == INVALID_HANDLE_VALUE)
        return false;
    BY_HANDLE_FILE_INFORMATION target;
    const BOOL read = GetFileInformationByHandle(check, &target);
    const DWORD error = read ? ERROR_SUCCESS : GetLastError();
    CloseHandle(check);
    if (!read)
    {
        SetLastError(error);
        return false;
    }
    if (Current->HasSourceIdentity &&
        SameIdentity(Current->SourceIdentity, target))
    {
        SetLastError(ERROR_INVALID_PARAMETER); // includes a different hard-link name
        return false;
    }
    // An F6 destination may be replaced by another process while the
    // background worker is copying. Neither attribute/ACL/ADS mutation nor
    // any retry may touch an unrelated replacement under the same filename.
    if (Current->CaptureTargetIdentity && Current->HasTargetIdentity &&
        !SameIdentity(Current->TargetIdentity, target))
    {
        SetLastError(ERROR_FILE_INVALID);
        return false;
    }
    return true;
}

inline HANDLE OpenRaw(const char* name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security,
                      DWORD disposition, DWORD attributes, HANDLE templateFile)
{
    if (Current == nullptr)
        return CreateFileA(name, access, share, security, disposition, attributes, templateFile);
    const wchar_t* path = Current->Resolve(name);
    if (path == nullptr)
        return INVALID_HANDLE_VALUE;
    if (Current->SourceToken == name &&
        ((access & (GENERIC_WRITE | FILE_WRITE_DATA | FILE_APPEND_DATA | WRITE_DAC | WRITE_OWNER | DELETE)) != 0 ||
            disposition != OPEN_EXISTING))
    {
        SetLastError(ERROR_ACCESS_DENIED);
        return INVALID_HANDLE_VALUE;
    }
    if (Current->TargetToken == name && disposition != CREATE_NEW &&
        ((access & (GENERIC_WRITE | FILE_WRITE_DATA | FILE_APPEND_DATA | WRITE_DAC | WRITE_OWNER | DELETE)) != 0 ||
            disposition == CREATE_ALWAYS || disposition == TRUNCATE_EXISTING) &&
        !BeforeTargetMutation(name, path))
        return INVALID_HANDLE_VALUE;
    // Validate the opened object before truncation. A name can be replaced
    // between the attribute probe and CreateFile; a source hard link must
    // never be truncated by CREATE_ALWAYS before its identity is checked.
    const bool truncate = disposition == CREATE_ALWAYS || disposition == TRUNCATE_EXISTING;
    // Unicode F6 is a no-overwrite operation. The destination may appear
    // after the panel preflight. Its very first write open must create a NEW
    // file, never open/truncate a file owned by another process.
    const bool firstMoveTargetWrite =
        Current->CaptureTargetIdentity && Current->TargetToken == name &&
        !Current->HasTargetIdentity &&
        (access & (GENERIC_WRITE | FILE_WRITE_DATA | FILE_APPEND_DATA |
                   FILE_WRITE_ATTRIBUTES | WRITE_DAC | WRITE_OWNER)) != 0;
    const bool existingMoveTargetWrite =
        Current->CaptureTargetIdentity && Current->TargetToken == name &&
        Current->HasTargetIdentity &&
        (access & (GENERIC_WRITE | FILE_WRITE_DATA | FILE_APPEND_DATA |
                   FILE_WRITE_ATTRIBUTES | WRITE_DAC | WRITE_OWNER)) != 0;
    // A retry must not CREATE a new file at the original destination if the
    // worker-owned target disappeared. Reopen only that exact object, then
    // confirm its identity before writing or truncating it.
    const DWORD safeDisposition = firstMoveTargetWrite ? CREATE_NEW :
        existingMoveTargetWrite &&
            (disposition == CREATE_ALWAYS || disposition == OPEN_ALWAYS)
            ? OPEN_EXISTING :
        disposition == CREATE_ALWAYS ? OPEN_ALWAYS :
        disposition == TRUNCATE_EXISTING ? OPEN_EXISTING : disposition;
    // Keep the source stable during a destructive cross-volume move.
    // A writer opened concurrently must not change bytes in a file that the
    // worker intends to remove after copying. Ordinary F5 retains its share
    // contract; W-only F6 rejects conflicting writers with sharing violation.
    const DWORD effectiveShare =
        Current->CaptureTargetIdentity && Current->SourceToken == name
        ? share & ~(FILE_SHARE_WRITE | FILE_SHARE_DELETE) : share;
    HANDLE file = CreateFileW(path, access, effectiveShare, security, safeDisposition,
        attributes | FILE_FLAG_OPEN_REPARSE_POINT, templateFile);
    const DWORD openError = GetLastError();
    if (file != INVALID_HANDLE_VALUE)
    {
        BY_HANDLE_FILE_INFORMATION information;
        const BOOL read = GetFileInformationByHandle(file, &information);
        const DWORD error = read ? ERROR_REPARSE_TAG_INVALID : GetLastError();
        if (!read || (information.dwFileAttributes &
                (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0)
        {
            CloseHandle(file);
            SetLastError(error);
            return INVALID_HANDLE_VALUE;
        }
        if (Current->SourceToken == name)
        {
            if (Current->HasSourceIdentity && !SameIdentity(Current->SourceIdentity, information))
            {
                CloseHandle(file);
                SetLastError(ERROR_FILE_INVALID);
                return INVALID_HANDLE_VALUE;
            }
            Current->SourceIdentity = information;
            Current->HasSourceIdentity = true;
        }
        else if (Current->HasSourceIdentity && SameIdentity(Current->SourceIdentity, information))
        {
            CloseHandle(file);
            SetLastError(ERROR_INVALID_PARAMETER);
            return INVALID_HANDLE_VALUE;
        }
        // F6's copy-then-delete is allowed only for the exact destination
        // object opened for writing by the copy worker. Retain the first
        // created identity; a replacement during retries must fail closed.
        if (Current->CaptureTargetIdentity && Current->TargetToken == name &&
            (access & (GENERIC_WRITE | FILE_WRITE_DATA | FILE_APPEND_DATA |
                       FILE_WRITE_ATTRIBUTES | WRITE_DAC | WRITE_OWNER)) != 0)
        {
            if (information.nFileIndexHigh == 0 && information.nFileIndexLow == 0)
            {
                CloseHandle(file);
                SetLastError(ERROR_FILE_INVALID);
                return INVALID_HANDLE_VALUE;
            }
            if (Current->HasTargetIdentity &&
                !SameIdentity(Current->TargetIdentity, information))
            {
                CloseHandle(file);
                SetLastError(ERROR_FILE_INVALID);
                return INVALID_HANDLE_VALUE;
            }
            Current->TargetIdentity = information;
            Current->HasTargetIdentity = true;
        }
        if (truncate && !SetEndOfFile(file)) // a newly opened handle is positioned at zero
        {
            const DWORD truncateError = GetLastError();
            CloseHandle(file);
            SetLastError(truncateError);
            return INVALID_HANDLE_VALUE;
        }
        SetLastError(openError);
    }
    return file;
}

inline DWORD Attributes(const char* name)
{
    if (Current == nullptr)
        return GetFileAttributesA(name);
    const wchar_t* path = Current->Resolve(name);
    return path == nullptr ? INVALID_FILE_ATTRIBUTES : GetFileAttributesW(path);
}

inline BOOL SetAttributes(const char* name, DWORD attributes)
{
    if (Current == nullptr)
        return SetFileAttributesA(name, attributes);
    const wchar_t* path = Current->Resolve(name);
    return path != nullptr && BeforeTargetMutation(name, path) && SetFileAttributesW(path, attributes);
}

inline BOOL Delete(const char* name)
{
    if (Current == nullptr)
        return DeleteFileA(name);
    const wchar_t* path = Current->Resolve(name);
    return path != nullptr && BeforeTargetMutation(name, path) && DeleteFileW(path);
}

inline BOOL Encrypt(const char* name)
{
    if (Current == nullptr)
        return EncryptFileA(name);
    const wchar_t* path = Current->Resolve(name);
    return path != nullptr && BeforeTargetMutation(name, path) && EncryptFileW(path);
}

inline BOOL Decrypt(const char* name, DWORD flags)
{
    if (Current == nullptr)
        return DecryptFileA(name, flags);
    const wchar_t* path = Current->Resolve(name);
    return path != nullptr && BeforeTargetMutation(name, path) && DecryptFileW(path, flags);
}

// Bind ACL inspection and mutation to an opened regular-file object.
// In the W worker a path probe followed by SetNamedSecurityInfoW is not
// sufficient: a replacement or hard link could appear between the calls.
inline HANDLE OpenSecurityFile(const char* name, DWORD access, bool write, DWORD& error)
{
    const wchar_t* path = Current->Resolve(name);
    if (path == nullptr)
    {
        error = GetLastError();
        return INVALID_HANDLE_VALUE;
    }
    const bool source = Current->SourceToken == name;
    if (write && (source || (Current->CaptureTargetIdentity && !Current->HasTargetIdentity)))
    {
        error = source ? ERROR_ACCESS_DENIED : ERROR_FILE_EXISTS;
        return INVALID_HANDLE_VALUE;
    }

    // Do not request FILE_READ_ATTRIBUTES in addition to the actual ACL
    // rights: the legacy owner-recovery path may have granted only
    // READ_CONTROL, WRITE_DAC and WRITE_OWNER temporarily.
    HANDLE handle = CreateFileW(path, access, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
    {
        error = GetLastError();
        return INVALID_HANDLE_VALUE;
    }
    BY_HANDLE_FILE_INFORMATION information{};
    error = ERROR_SUCCESS;
    if (!GetFileInformationByHandle(handle, &information))
        error = GetLastError();
    else if ((information.dwFileAttributes &
        (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0)
        error = ERROR_REPARSE_TAG_INVALID;
    else if (source && Current->HasSourceIdentity &&
        !SameIdentity(Current->SourceIdentity, information))
        error = ERROR_FILE_INVALID;
    else if (!source && Current->HasSourceIdentity &&
        SameIdentity(Current->SourceIdentity, information))
        error = ERROR_INVALID_PARAMETER;
    else if (!source && Current->CaptureTargetIdentity &&
        (!Current->HasTargetIdentity || !SameIdentity(Current->TargetIdentity, information)))
        error = ERROR_FILE_INVALID;

    if (error != ERROR_SUCCESS)
    {
        CloseHandle(handle);
        return INVALID_HANDLE_VALUE;
    }
    return handle;
}

inline DWORD GetSecurity(char* name, SE_OBJECT_TYPE type, SECURITY_INFORMATION requested,
                         PSID* owner, PSID* group, PACL* dacl, PACL* sacl, PSECURITY_DESCRIPTOR* descriptor)
{
    if (Current == nullptr)
        return GetNamedSecurityInfoA(name, type, requested, owner, group, dacl, sacl, descriptor);
    if (type != SE_FILE_OBJECT)
        return ERROR_INVALID_PARAMETER;
    DWORD access = READ_CONTROL;
    if ((requested & SACL_SECURITY_INFORMATION) != 0)
        access |= ACCESS_SYSTEM_SECURITY;
    DWORD error;
    HANDLE handle = OpenSecurityFile(name, access, false, error);
    if (handle == INVALID_HANDLE_VALUE)
        return error;
    error = GetSecurityInfo(handle, type, requested, owner, group, dacl, sacl, descriptor);
    CloseHandle(handle);
    return error;
}

inline DWORD SetSecurity(char* name, SE_OBJECT_TYPE type, SECURITY_INFORMATION requested,
                         PSID owner, PSID group, PACL dacl, PACL sacl)
{
    if (Current == nullptr)
        return SetNamedSecurityInfoA(name, type, requested, owner, group, dacl, sacl);
    if (type != SE_FILE_OBJECT)
        return ERROR_INVALID_PARAMETER;
    DWORD access = 0;
    if ((requested & (DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION |
                      UNPROTECTED_DACL_SECURITY_INFORMATION)) != 0)
    {
        // SetSecurityInfo can inspect the existing DACL during inheritance.
        // Keep the handle compatible with the legacy owner-recovery ACL:
        // request security read access, not file data or attribute access.
        access |= READ_CONTROL | WRITE_DAC;
    }
    if ((requested & (OWNER_SECURITY_INFORMATION | GROUP_SECURITY_INFORMATION)) != 0)
        access |= WRITE_OWNER;
    if ((requested & (SACL_SECURITY_INFORMATION | PROTECTED_SACL_SECURITY_INFORMATION |
                      UNPROTECTED_SACL_SECURITY_INFORMATION)) != 0)
        access |= ACCESS_SYSTEM_SECURITY;
    DWORD error;
    HANDLE handle = OpenSecurityFile(name, access, true, error);
    if (handle == INVALID_HANDLE_VALUE)
        return error;
    error = SetSecurityInfo(handle, type, requested, owner, group, dacl, sacl);
    CloseHandle(handle);
    return error;
}
} // namespace WorkerCopyIo
} // namespace Salamander

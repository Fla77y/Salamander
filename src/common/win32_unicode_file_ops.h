// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "utf16_disk_path.h"
#include "win32_long_path.h"

#include <windows.h>
#include <winioctl.h>
#include <aclapi.h>
#include <algorithm>
#include <new>
#include <string>
#include <atomic>
#include <cstddef>
#include <cstring>
#include <cwchar>
#include <vector>

#pragma comment(lib, "advapi32.lib")

namespace Salamander
{
namespace UnicodeFileOperationsDetail
{
// Only valid on Windows, where wchar_t and char16_t are both UTF-16 units.
// Do not use CP_ACP, WideCharToMultiByte or a narrow filename intermediate.
inline bool TryGetExtendedPath(const Utf16DiskPath& path,
                               std::wstring& extended,
                               DWORD& error)
{
    static_assert(sizeof(wchar_t) == sizeof(char16_t),
                  "Unicode filesystem operations require Win32 UTF-16 wchar_t");
    extended.clear();
    if (path.Value().empty())
    {
        error = ERROR_INVALID_PARAMETER;
        return false;
    }
    const std::wstring widePath(path.Value().begin(), path.Value().end());
    return TryMakeExtendedLengthPath(widePath.c_str(), extended, error);
}

struct CopyIdentityCheck
{
    const BY_HANDLE_FILE_INFORMATION* expected;
    BY_HANDLE_FILE_INFORMATION staging{};
    DWORD error = ERROR_SUCCESS;
    bool verified = false;
};

inline bool HasRegularFileIdentity(const BY_HANDLE_FILE_INFORMATION& info)
{
    return (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) == 0 &&
        (info.nFileIndexHigh || info.nFileIndexLow);
}

inline bool IsSameRegularFile(const BY_HANDLE_FILE_INFORMATION& expected,
                              const BY_HANDLE_FILE_INFORMATION& actual)
{
    return HasRegularFileIdentity(actual) &&
        actual.dwVolumeSerialNumber == expected.dwVolumeSerialNumber &&
        actual.nFileIndexHigh == expected.nFileIndexHigh &&
        actual.nFileIndexLow == expected.nFileIndexLow;
}

inline DWORD CALLBACK VerifyCopyHandles(LARGE_INTEGER, LARGE_INTEGER, LARGE_INTEGER, LARGE_INTEGER,
                                        DWORD, DWORD reason, HANDLE source, HANDLE destination, LPVOID data)
{
    auto& check = *static_cast<CopyIdentityCheck*>(data);
    if (check.verified && reason != CALLBACK_STREAM_SWITCH)
        return PROGRESS_CONTINUE;

    // Each stream must still belong to the originally opened source file.
    BY_HANDLE_FILE_INFORMATION actual{};
    if (!GetFileInformationByHandle(source, &actual))
    {
        check.error = GetLastError();
        return PROGRESS_CANCEL;
    }
    if (!IsSameRegularFile(*check.expected, actual))
    {
        check.error = ERROR_FILE_INVALID;
        return PROGRESS_CANCEL;
    }

    if (check.verified)
    {
        // CopyFileExW may provide a destination ADS handle without permission
        // to query its file metadata. The first stream established the staging
        // identity; PublishVerifiedCopy reopens and verifies it before rename.
        return PROGRESS_CONTINUE;
    }

    BY_HANDLE_FILE_INFORMATION staging{};
    if (!GetFileInformationByHandle(destination, &staging))
    {
        check.error = GetLastError();
        return PROGRESS_CANCEL;
    }
    if (!HasRegularFileIdentity(staging))
    {
        check.error = ERROR_FILE_INVALID;
        return PROGRESS_CANCEL;
    }
    check.staging = staging;
    check.verified = true;
    return PROGRESS_CONTINUE;
}

inline bool TryRenameOpenFileNoOverwrite(HANDLE file, const std::wstring& target, DWORD& error)
{
    FILE_RENAME_INFO info{}; // ReplaceIfExists and RootDirectory stay unset.
    info.FileNameLength = static_cast<DWORD>(target.size() * sizeof(wchar_t));
    constexpr auto headerBytes = offsetof(FILE_RENAME_INFO, FileName);
    std::vector<unsigned char> buffer(headerBytes + info.FileNameLength + sizeof(wchar_t));
    memcpy(buffer.data(), &info, headerBytes);
    memcpy(buffer.data() + headerBytes, target.c_str(), info.FileNameLength + sizeof(wchar_t));
    if (!SetFileInformationByHandle(file, FileRenameInfo, buffer.data(), static_cast<DWORD>(buffer.size())))
    {
        error = GetLastError();
        return false;
    }
    error = ERROR_SUCCESS;
    return true;
}

// Positive proof on the pinned staged file, before any final-name publication.
// A named stream of size zero is still a named stream.
inline bool VerifyOnlyPrimaryCopyStream(HANDLE file, DWORD& error)
{
    DWORD flags = 0;
    if (!GetVolumeInformationByHandleW(file, nullptr, 0, nullptr, nullptr, &flags, nullptr, 0))
    {
        error = GetLastError();
        return false;
    }
    if (!(flags & FILE_NAMED_STREAMS))
        return true;
    alignas(FILE_STREAM_INFO) BYTE buffer[65536]{};
    if (!GetFileInformationByHandleEx(file, FileStreamInfo, buffer, sizeof(buffer)))
    {
        error = GetLastError();
        return false;
    }
    const auto* stream = reinterpret_cast<const FILE_STREAM_INFO*>(buffer);
    constexpr wchar_t primary[] = L"::$DATA";
    if (stream->NextEntryOffset || stream->StreamNameLength != sizeof(primary) - sizeof(wchar_t) ||
        std::memcmp(stream->StreamName, primary, sizeof(primary) - sizeof(wchar_t)) != 0)
    {
        error = ERROR_NOT_SUPPORTED;
        return false;
    }
    return true;
}

// Change only the requested ordinary attributes on a pinned copy object.
// Preserve other settable flags; do not pass filesystem-managed flags such
// as compression, encryption, directory or reparse-point to FileBasicInfo.
inline bool SetVerifiedCopyBasicAttributes(HANDLE object, DWORD desired, DWORD mask, DWORD& error)
{
    constexpr DWORD settable = FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN |
        FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_ARCHIVE | FILE_ATTRIBUTE_NOT_CONTENT_INDEXED |
        FILE_ATTRIBUTE_OFFLINE | FILE_ATTRIBUTE_TEMPORARY;
    BY_HANDLE_FILE_INFORMATION current{};
    if (!GetFileInformationByHandle(object, &current))
    {
        error = GetLastError();
        return false;
    }
    desired &= mask;
    if ((current.dwFileAttributes & mask) == desired)
        return true;
    FILE_BASIC_INFO basic{};
    basic.FileAttributes = (current.dwFileAttributes & settable & ~mask) | desired;
    if (!basic.FileAttributes)
        basic.FileAttributes = FILE_ATTRIBUTE_NORMAL;
    if (!SetFileInformationByHandle(object, FileBasicInfo, &basic, sizeof(basic)) ||
        !GetFileInformationByHandle(object, &current))
    {
        error = GetLastError();
        return false;
    }
    if ((current.dwFileAttributes & mask) != desired)
    {
        error = ERROR_INVALID_DATA;
        return false;
    }
    return true;
}

// Only the F5 tree path opts in. When a readonly staging file requires
// another access mode, both handles must remain pinned through verification.
struct CopyCompressionPolicy
{
    bool compressed;
    HANDLE* retainedGuard = nullptr;
};

struct CopyPublicationGuard
{
    HANDLE handle = INVALID_HANDLE_VALUE;
    ~CopyPublicationGuard() { if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle); }
};

// The primary handle denies DELETE sharing. If it lacks data-write access,
// a second handle on that exact object denies WRITE sharing, including while
// the two handles are retained for the tree's named-stream verification.
inline bool PrepareVerifiedCopyCompression(HANDLE staged, bool writable,
    const BY_HANDLE_FILE_INFORMATION& identity, bool compressed,
    CopyPublicationGuard& additional, DWORD& error)
{
    const bool change = ((identity.dwFileAttributes & FILE_ATTRIBUTE_COMPRESSED) != 0) != compressed;
    const bool readOnly = change && (identity.dwFileAttributes & FILE_ATTRIBUTE_READONLY) != 0;
    const auto restore = [&]()
    {
        if (!readOnly)
            return true;
        DWORD restoreError = ERROR_SUCCESS;
        if (SetVerifiedCopyBasicAttributes(staged, FILE_ATTRIBUTE_READONLY,
                                           FILE_ATTRIBUTE_READONLY, restoreError))
            return true;
        if (error == ERROR_SUCCESS)
            error = restoreError;
        return false;
    };
    if (readOnly && !SetVerifiedCopyBasicAttributes(staged, 0, FILE_ATTRIBUTE_READONLY, error))
    {
        restore();
        return false;
    }

    bool ok = true;
    if (!writable)
    {
        // Metadata-only access does not participate in data sharing checks.
        // ReOpenFile uses the existing object, not another pathname lookup.
        const DWORD access = change ? GENERIC_READ | GENERIC_WRITE : FILE_READ_DATA | FILE_READ_ATTRIBUTES;
        additional.handle = ReOpenFile(staged, access, FILE_SHARE_READ | FILE_SHARE_DELETE,
                                       FILE_FLAG_OPEN_REPARSE_POINT);
        if (additional.handle == INVALID_HANDLE_VALUE)
        {
            error = GetLastError();
            ok = false;
        }
        else
        {
            BY_HANDLE_FILE_INFORMATION actual{};
            if (!GetFileInformationByHandle(additional.handle, &actual))
            {
                error = GetLastError();
                ok = false;
            }
            else if (!IsSameRegularFile(identity, actual))
            {
                error = ERROR_FILE_INVALID;
                ok = false;
            }
        }
    }
    const HANDLE data = writable ? staged : additional.handle;
    if (ok && change)
    {
        USHORT format = compressed ? COMPRESSION_FORMAT_DEFAULT : COMPRESSION_FORMAT_NONE;
        DWORD returned = 0;
        if (!DeviceIoControl(data, FSCTL_SET_COMPRESSION, &format, sizeof(format),
                             nullptr, 0, &returned, nullptr) ||
            !SetFileTime(data, &identity.ftCreationTime, &identity.ftLastAccessTime, &identity.ftLastWriteTime))
        {
            error = GetLastError();
            ok = false;
        }
    }
    if (!restore())
        ok = false;
    if (!ok)
        return false;
    BY_HANDLE_FILE_INFORMATION actual{};
    if (!GetFileInformationByHandle(staged, &actual))
    {
        error = GetLastError();
        return false;
    }
    if (!IsSameRegularFile(identity, actual) ||
        ((actual.dwFileAttributes & FILE_ATTRIBUTE_COMPRESSED) != 0) != compressed ||
        actual.nFileSizeHigh != identity.nFileSizeHigh || actual.nFileSizeLow != identity.nFileSizeLow)
    {
        error = ERROR_INVALID_DATA;
        return false;
    }
    error = ERROR_SUCCESS;
    return true;
}

// Copy Security matches the original worker's owner/group/DACL contract.
// Capture from an already pinned source, never an ANSI name. SACLs and
// mandatory labels are not part of this legacy Copy Security option.
class CopySecuritySnapshot
{
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    PSID owner = nullptr, group = nullptr;
    PACL acl = nullptr;
    SECURITY_DESCRIPTOR_CONTROL control{};

    bool SameDacl(const CopySecuritySnapshot& other) const noexcept
    {
        const bool protectedDacl = (control & SE_DACL_PROTECTED) != 0;
        if ((control & SE_DACL_PROTECTED) != (other.control & SE_DACL_PROTECTED) ||
            (acl == nullptr) != (other.acl == nullptr))
            return false;
        if (!acl)
            return true;
        // An unprotected destination recalculates its inherited ACEs from
        // its own parent. Its explicit ACEs must retain their exact order.
        const auto next = [protectedDacl](PACL list, DWORD& index,
                                           const ACE_HEADER*& ace) noexcept
        {
            ace = nullptr;
            while (index < list->AceCount)
            {
                LPVOID raw = nullptr;
                if (!GetAce(list, index++, &raw))
                    return false;
                const auto* entry = static_cast<const ACE_HEADER*>(raw);
                if (protectedDacl || !(entry->AceFlags & INHERITED_ACE))
                {
                    ace = entry;
                    break;
                }
            }
            return true;
        };
        DWORD left = 0, right = 0;
        for (;;)
        {
            const ACE_HEADER* a = nullptr;
            const ACE_HEADER* b = nullptr;
            if (!next(acl, left, a) || !next(other.acl, right, b))
                return false;
            if (!a || !b)
                return !a && !b;
            if (a->AceSize != b->AceSize || std::memcmp(a, b, a->AceSize) != 0)
                return false;
        }
    }

public:
    CopySecuritySnapshot() = default;
    CopySecuritySnapshot(const CopySecuritySnapshot&) = delete;
    CopySecuritySnapshot& operator=(const CopySecuritySnapshot&) = delete;
    ~CopySecuritySnapshot() { if (descriptor) LocalFree(descriptor); }

    DWORD Read(HANDLE source) noexcept
    {
        if (descriptor)
            return ERROR_INVALID_PARAMETER;
        const DWORD error = GetSecurityInfo(source, SE_FILE_OBJECT,
            OWNER_SECURITY_INFORMATION | GROUP_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION,
            &owner, &group, nullptr, nullptr, &descriptor);
        if (error != ERROR_SUCCESS)
            return error;
        if (!descriptor || !IsValidSecurityDescriptor(descriptor) ||
            !owner || !group || !IsValidSid(owner) || !IsValidSid(group))
            return ERROR_INVALID_DATA;
        BOOL present = FALSE, defaulted = FALSE;
        DWORD revision = 0;
        if (!GetSecurityDescriptorDacl(descriptor, &present, &acl, &defaulted) ||
            !GetSecurityDescriptorControl(descriptor, &control, &revision))
            return GetLastError();
        // An absent DACL must never silently become a permissive NULL DACL.
        return present && (!acl || IsValidAcl(acl)) ? ERROR_SUCCESS : ERROR_INVALID_DATA;
    }

    DWORD Verify(HANDLE target) const noexcept
    {
        if (!descriptor)
            return ERROR_INVALID_PARAMETER;
        CopySecuritySnapshot actual;
        const DWORD error = actual.Read(target);
        if (error != ERROR_SUCCESS)
            return error;
        return EqualSid(owner, actual.owner) && EqualSid(group, actual.group) &&
            SameDacl(actual) ? ERROR_SUCCESS : ERROR_INVALID_DATA;
    }

    DWORD Apply(HANDLE target) const noexcept
    {
        if (!descriptor)
            return ERROR_INVALID_PARAMETER;
        CopySecuritySnapshot current;
        DWORD error = current.Read(target);
        if (error != ERROR_SUCCESS)
            return error;
        // Do not request WRITE_OWNER to assign an already matching SID.
        // Set owner/group first; inheritance may depend on CREATOR OWNER.
        SECURITY_INFORMATION fields = 0;
        if (!EqualSid(owner, current.owner))
            fields |= OWNER_SECURITY_INFORMATION;
        if (!EqualSid(group, current.group))
            fields |= GROUP_SECURITY_INFORMATION;
        if (fields)
        {
            error = SetSecurityInfo(target, SE_FILE_OBJECT, fields,
                (fields & OWNER_SECURITY_INFORMATION) ? owner : nullptr,
                (fields & GROUP_SECURITY_INFORMATION) ? group : nullptr,
                nullptr, nullptr);
            if (error != ERROR_SUCCESS)
                return error;
        }
        const SECURITY_INFORMATION protection = (control & SE_DACL_PROTECTED) ?
            PROTECTED_DACL_SECURITY_INFORMATION : UNPROTECTED_DACL_SECURITY_INFORMATION;
        error = SetSecurityInfo(target, SE_FILE_OBJECT, DACL_SECURITY_INFORMATION | protection,
            nullptr, nullptr, acl, nullptr);
        return error == ERROR_SUCCESS ? Verify(target) : error;
    }
};

// Obtain security rights on the original verified staging handle. If
// WRITE_OWNER is not granted, matching owner/group can still be preserved.
// Do not change the process token or use a path-based ACL setter.
inline HANDLE OpenCopyTargetWithSecurity(const wchar_t* path, DWORD access,
                                         DWORD sharing, DWORD flags, bool security)
{
    if (security)
    {
        access |= READ_CONTROL | WRITE_DAC;
        const HANDLE full = CreateFileW(path, access | WRITE_OWNER, sharing,
            nullptr, OPEN_EXISTING, flags, nullptr);
        if (full != INVALID_HANDLE_VALUE)
            return full;
        const DWORD error = GetLastError();
        if (error != ERROR_ACCESS_DENIED && error != ERROR_PRIVILEGE_NOT_HELD)
            return INVALID_HANDLE_VALUE;
    }
    return CreateFileW(path, access, sharing, nullptr, OPEN_EXISTING, flags, nullptr);
}

inline bool PublishVerifiedCopy(const std::wstring& temporary, const std::wstring& destination,
                                const BY_HANDLE_FILE_INFORMATION& expected, DWORD& error,
                                HANDLE* retainDestination = nullptr, bool onlyPrimaryStream = false,
                                bool clearReadOnly = false, DWORD basicMask = 0, DWORD basicDesired = 0,
                                const CopyCompressionPolicy* compression = nullptr,
                                const CopySecuritySnapshot* security = nullptr,
                                bool alreadyInUnpublishedTree = false)
{
    // A cross-volume move retains this exact published file for byte/stream
    // verification. Request read access before publication, not by releasing
    // the identity lock and reopening the destination name afterwards.
    const DWORD access = DELETE | FILE_READ_ATTRIBUTES | FILE_WRITE_ATTRIBUTES |
        ((retainDestination != nullptr || onlyPrimaryStream) ? GENERIC_READ : 0);
    CopyPublicationGuard guard, additional;
    bool writable = false;
    if (compression)
    {
        // Prefer a single, fully exclusive data-write handle. A readonly
        // staging file may require a metadata handle and a second data lock.
        guard.handle = OpenCopyTargetWithSecurity(temporary.c_str(), access | GENERIC_READ | GENERIC_WRITE,
            FILE_SHARE_READ, FILE_FLAG_OPEN_REPARSE_POINT, security != nullptr);
        writable = guard.handle != INVALID_HANDLE_VALUE;
    }
    if (guard.handle == INVALID_HANDLE_VALUE)
        guard.handle = OpenCopyTargetWithSecurity(temporary.c_str(), access,
            FILE_SHARE_READ | (compression ? FILE_SHARE_WRITE : 0),
            FILE_FLAG_OPEN_REPARSE_POINT, security != nullptr);
    const HANDLE staged = guard.handle;
    if (staged == INVALID_HANDLE_VALUE)
    {
        error = GetLastError();
        return false;
    }
    BY_HANDLE_FILE_INFORMATION actual{};
    if (!GetFileInformationByHandle(staged, &actual))
    {
        error = GetLastError();
        return false;
    }
    if (!IsSameRegularFile(expected, actual))
    {
        error = ERROR_FILE_INVALID;
        return false;
    }

    if (compression && !PrepareVerifiedCopyCompression(staged, writable, actual,
            compression->compressed, additional, error))
        return false;

    if (onlyPrimaryStream && !VerifyOnlyPrimaryCopyStream(staged, error))
        return false;

    if (security)
    {
        error = security->Apply(staged);
        if (error != ERROR_SUCCESS)
            return false;
    }

    if (clearReadOnly)
    {
        basicMask |= FILE_ATTRIBUTE_READONLY;
        basicDesired &= ~FILE_ATTRIBUTE_READONLY;
    }
    if (basicMask && !SetVerifiedCopyBasicAttributes(staged, basicDesired, basicMask, error))
        return false;

    // A child copied directly into an unpublished tree needs no second
    // rename: the enclosing directory is the publication boundary.
    if (alreadyInUnpublishedTree || TryRenameOpenFileNoOverwrite(staged, destination, error))
    {
        error = ERROR_SUCCESS;
        if (retainDestination != nullptr)
        {
            *retainDestination = staged;
            guard.handle = INVALID_HANDLE_VALUE;
            if (compression && compression->retainedGuard)
            {
                *compression->retainedGuard = additional.handle;
                additional.handle = INVALID_HANDLE_VALUE;
            }
        }
        return true;
    }

    // Delete only the verified staging object and retain the rename error.
    if ((actual.dwFileAttributes | basicDesired) & FILE_ATTRIBUTE_READONLY)
    {
        FILE_BASIC_INFO basic{};
        basic.FileAttributes = FILE_ATTRIBUTE_NORMAL;
        SetFileInformationByHandle(staged, FileBasicInfo, &basic, sizeof(basic));
    }
    FILE_DISPOSITION_INFO remove{TRUE};
    SetFileInformationByHandle(staged, FileDispositionInfo, &remove, sizeof(remove));
    return false;
}
} // namespace UnicodeFileOperationsDetail

// Resolve a regular file by its Win32 volume/file ID without ever using its
// ANSI alias. Capture before displaying a modal operation confirmation,
// and compare again before starting any destructive action.
inline bool TryReadUnicodeRegularFileIdentity(
    const Utf16DiskPath& file, BY_HANDLE_FILE_INFORMATION& identity, DWORD& error)
{
    identity = {};
    std::wstring path;
    if (!UnicodeFileOperationsDetail::TryGetExtendedPath(file, path, error))
        return false;
    const HANDLE handle = CreateFileW(
        path.c_str(), FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
    {
        error = GetLastError();
        return false;
    }
    const BOOL inspected = GetFileInformationByHandle(handle, &identity);
    error = inspected ? ERROR_SUCCESS : GetLastError();
    CloseHandle(handle);
    if (!inspected)
        return false;
    if (!UnicodeFileOperationsDetail::HasRegularFileIdentity(identity))
    {
        error = ERROR_FILE_INVALID;
        return false;
    }
    return true;
}

// All operations use fully qualified validated UTF-16 paths and reject an
// existing destination. They never access or truncate a legacy ANSI path.
// These helpers are not a replacement for Salamander's file-operation engine:
// progress, cancellation, policy, ACL and plugin integration still need migration.
inline bool TryCopyUnicodeFileNoOverwrite(const Utf16DiskPath& source,
                                          const Utf16DiskPath& destination,
                                          DWORD& error,
                                          const BY_HANDLE_FILE_INFORMATION* expectedSource = nullptr,
                                          HANDLE* retainDestination = nullptr,
                                          bool ignoreAlternateStreams = false,
                                          bool clearReadOnly = false,
                                          DWORD basicMask = 0, DWORD basicDesired = 0,
                                          const UnicodeFileOperationsDetail::CopyCompressionPolicy* compression = nullptr,
                                          const UnicodeFileOperationsDetail::CopySecuritySnapshot* security = nullptr,
                                          bool alreadyInUnpublishedTree = false)
{
    if (compression && compression->retainedGuard)
        *compression->retainedGuard = INVALID_HANDLE_VALUE;
    if (((ignoreAlternateStreams || clearReadOnly || basicMask || compression || security || alreadyInUnpublishedTree) && expectedSource == nullptr) ||
        (compression && retainDestination && !compression->retainedGuard))
    {
        if (retainDestination)
            *retainDestination = INVALID_HANDLE_VALUE;
        error = ERROR_INVALID_PARAMETER;
        return false;
    }
    if (retainDestination != nullptr)
    {
        *retainDestination = INVALID_HANDLE_VALUE;
        if (expectedSource == nullptr)
        {
            error = ERROR_INVALID_PARAMETER;
            return false;
        }
    }
    std::wstring sourcePath, destinationPath;
    if (!UnicodeFileOperationsDetail::TryGetExtendedPath(source, sourcePath, error) ||
        !UnicodeFileOperationsDetail::TryGetExtendedPath(destination, destinationPath, error))
        return false;

    // Preserve the existing no-overwrite error contract for callers.
    if (GetFileAttributesW(destinationPath.c_str()) != INVALID_FILE_ATTRIBUTES)
    {
        error = ERROR_FILE_EXISTS;
        return false;
    }
    error = GetLastError();
    if (error != ERROR_FILE_NOT_FOUND)
        return false;

    // Publish only a fully copied file. CopyFileW directly to the final
    // name can expose incomplete bytes while the copy is still running.
    // Stage in the destination directory, then atomically rename on the
    // same volume without MOVEFILE_REPLACE_EXISTING. The explicit tree-only
    // exception writes directly to a child of the unpublished staging root;
    // its final public pathname is still not visible until the root rename.
    static std::atomic<unsigned long long> nextCopyId{0};
    const std::size_t slash = destinationPath.find_last_of(L'\\');
    if (slash == std::wstring::npos)
    {
        error = ERROR_INVALID_NAME;
        return false;
    }
    const std::wstring targetDirectory = destinationPath.substr(0, slash + 1);
    for (unsigned attempt = 0; attempt != 8; ++attempt)
    {
        wchar_t candidate[88];
        swprintf_s(candidate, L".opensal-copy-%08lX-%016llX-%016llX.tmp",
                   static_cast<unsigned long>(GetCurrentProcessId()),
                   static_cast<unsigned long long>(GetTickCount64()),
                   ++nextCopyId);
        const std::wstring temporary = alreadyInUnpublishedTree ? destinationPath : targetDirectory + candidate;
        if (temporary.size() >= 32767)
        {
            error = ERROR_FILENAME_EXCED_RANGE;
            return false;
        }
        UnicodeFileOperationsDetail::CopyIdentityCheck check{expectedSource};
        // WinBase.h in the Windows 11 SDK defines COPY_FILE_SKIP_ALTERNATE_STREAMS
        // for CopyFileEx/CopyFile2 from NTDDI_WIN10_VB. The host still compiles
        // with legacy WINVER; do not change unrelated declarations globally.
        constexpr DWORD skipAlternateStreamsFlag = 0x00008000;
        const DWORD copyFlags = COPY_FILE_FAIL_IF_EXISTS |
            (ignoreAlternateStreams ? skipAlternateStreamsFlag : 0);
        const BOOL copied = expectedSource
            ? CopyFileExW(sourcePath.c_str(), temporary.c_str(), UnicodeFileOperationsDetail::VerifyCopyHandles,
                          &check, nullptr, copyFlags)
            : CopyFileW(sourcePath.c_str(), temporary.c_str(), TRUE);
        if (!copied)
        {
            error = check.error != ERROR_SUCCESS ? check.error : GetLastError();
            if (!alreadyInUnpublishedTree && (error == ERROR_FILE_EXISTS || error == ERROR_ALREADY_EXISTS))
                continue; // Never delete a candidate we did not create.
            // A failure does not prove that this process created the
            // temporary file: another process may have created a protected
            // entry of the same name immediately before CopyFileW. Never
            // delete an unowned path. No final destination was published.
            return false;
        }

        if (expectedSource)
        {
            if (!check.verified)
            {
                error = ERROR_FILE_INVALID;
                return false;
            }
            return UnicodeFileOperationsDetail::PublishVerifiedCopy(temporary, destinationPath, check.staging,
                                                                     error, retainDestination, ignoreAlternateStreams, clearReadOnly,
                                                                     basicMask, basicDesired, compression, security,
                                                                      alreadyInUnpublishedTree);
        }

        if (MoveFileExW(temporary.c_str(), destinationPath.c_str(), 0))
        {
            error = ERROR_SUCCESS;
            return true;
        }
        error = GetLastError();
        // Preserve the original Win32 error, not a cleanup error.
        SetFileAttributesW(temporary.c_str(), FILE_ATTRIBUTE_NORMAL);
        DeleteFileW(temporary.c_str());
        return false;
    }
    error = ERROR_ALREADY_EXISTS;
    return false;
}

// Same-volume move/rename; deliberately no MOVEFILE_COPY_ALLOWED fallback.
// Cross-volume copy+delete is not atomic and must be handled by the future
// full file-operation engine with appropriate verification and recovery.
inline bool TryMoveUnicodeFileNoOverwrite(const Utf16DiskPath& source,
                                          const Utf16DiskPath& destination,
                                          DWORD& error,
                                          const BY_HANDLE_FILE_INFORMATION* expectedSource = nullptr)
{
    std::wstring sourcePath, destinationPath;
    if (!UnicodeFileOperationsDetail::TryGetExtendedPath(source, sourcePath, error) ||
        !UnicodeFileOperationsDetail::TryGetExtendedPath(destination, destinationPath, error))
        return false;

    if (expectedSource != nullptr)
    {
        const HANDLE original = CreateFileW(
            sourcePath.c_str(), DELETE | FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        if (original == INVALID_HANDLE_VALUE)
        {
            error = GetLastError();
            return false;
        }
        BY_HANDLE_FILE_INFORMATION actual{};
        bool renamed = false;
        if (!GetFileInformationByHandle(original, &actual))
            error = GetLastError();
        else if (!UnicodeFileOperationsDetail::IsSameRegularFile(
                     *expectedSource, actual))
            error = ERROR_FILE_INVALID;
        else
            renamed = UnicodeFileOperationsDetail::TryRenameOpenFileNoOverwrite(
                original, destinationPath, error);
        CloseHandle(original);
        return renamed;
    }

    if (!MoveFileExW(sourcePath.c_str(), destinationPath.c_str(), 0))
    {
        error = GetLastError();
        return false;
    }
    error = ERROR_SUCCESS;
    return true;
}

// Same-volume directory move preserves the complete subtree without a
// recursive copy/delete or a fall back to the legacy ANSI operation engine.
// The source must be an ordinary directory (never a junction/symlink), and
// the destination must not exist. MOVEFILE_COPY_ALLOWED is intentionally off.
inline bool TryMoveUnicodeDirectoryNoOverwrite(const Utf16DiskPath& source,
                                               const Utf16DiskPath& destination,
                                               DWORD& error)
{
    std::wstring sourcePath, destinationPath;
    if (!UnicodeFileOperationsDetail::TryGetExtendedPath(source, sourcePath, error) ||
        !UnicodeFileOperationsDetail::TryGetExtendedPath(destination, destinationPath, error))
        return false;

    if (CompareStringOrdinal(sourcePath.c_str(), -1,
                             destinationPath.c_str(), -1, TRUE) == CSTR_EQUAL)
    {
        error = ERROR_ALREADY_EXISTS;
        return false;
    }

    const DWORD sourceAttributes = GetFileAttributesW(sourcePath.c_str());
    if (sourceAttributes == INVALID_FILE_ATTRIBUTES)
    {
        error = GetLastError();
        return false;
    }
    if ((sourceAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
        (sourceAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
    {
        error = ERROR_ACCESS_DENIED;
        return false;
    }

    const DWORD destinationAttributes = GetFileAttributesW(destinationPath.c_str());
    if (destinationAttributes != INVALID_FILE_ATTRIBUTES)
    {
        error = ERROR_ALREADY_EXISTS;
        return false;
    }
    error = GetLastError();
    if (error != ERROR_FILE_NOT_FOUND)
        return false;

    if (!MoveFileExW(sourcePath.c_str(), destinationPath.c_str(), 0))
    {
        error = GetLastError();
        return false;
    }
    error = ERROR_SUCCESS;
    return true;
}

// Permanently delete only the file whose identity was confirmed before the
// user's modal F8 prompt. Reopen with DELETE and revalidate by handle in the
// same operation so path replacement cannot redirect deletion to another file.
inline bool TryDeleteUnicodeFileWithIdentity(
    const Utf16DiskPath& file, const BY_HANDLE_FILE_INFORMATION& expected,
    DWORD& error)
{
    std::wstring path;
    if (!UnicodeFileOperationsDetail::TryGetExtendedPath(file, path, error))
        return false;
    const HANDLE handle = CreateFileW(
        path.c_str(), DELETE | FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
    {
        error = GetLastError();
        return false;
    }

    BY_HANDLE_FILE_INFORMATION actual{};
    bool deleted = false;
    if (!GetFileInformationByHandle(handle, &actual))
        error = GetLastError();
    else if (!UnicodeFileOperationsDetail::IsSameRegularFile(expected, actual))
        error = ERROR_FILE_INVALID;
    else
    {
        FILE_DISPOSITION_INFO disposition{TRUE};
        deleted = SetFileInformationByHandle(
            handle, FileDispositionInfo, &disposition, sizeof(disposition)) != FALSE;
        error = deleted ? ERROR_SUCCESS : GetLastError();
    }
    CloseHandle(handle);
    return deleted;
}

// Before deleting a copied source, recheck the capabilities of the actual
// opened files. The preparation-time ADS enumeration is not a lifetime lock.
// On a target without named streams, accept only a positively established
// stream-free source; an unavailable/failed query must retain the original.
inline bool VerifyMoveToStreamlessTarget(HANDLE source, HANDLE target, DWORD& error)
{
    DWORD targetFlags = 0;
    if (!GetVolumeInformationByHandleW(target, nullptr, 0, nullptr, nullptr,
                                       &targetFlags, nullptr, 0))
    {
        error = GetLastError();
        return false;
    }
    if ((targetFlags & FILE_NAMED_STREAMS) != 0)
        return true;

    DWORD sourceFlags = 0;
    if (!GetVolumeInformationByHandleW(source, nullptr, 0, nullptr, nullptr,
                                       &sourceFlags, nullptr, 0))
    {
        error = GetLastError();
        return false;
    }
    if ((sourceFlags & FILE_NAMED_STREAMS) == 0)
        return true;

    // FileStreamInfo reports the stream names on the pinned source handle.
    // Only the single unnamed data stream is acceptable, even if a named
    // stream would have size zero. A too-small buffer fails closed as well.
    alignas(FILE_STREAM_INFO) BYTE buffer[65536] = {};
    if (!GetFileInformationByHandleEx(source, FileStreamInfo, buffer, sizeof(buffer)))
    {
        error = GetLastError();
        return false;
    }
    const auto* stream = reinterpret_cast<const FILE_STREAM_INFO*>(buffer);
    constexpr wchar_t defaultStream[] = L"::$DATA";
    constexpr DWORD defaultNameBytes = sizeof(defaultStream) - sizeof(wchar_t);
    if (stream->NextEntryOffset != 0 ||
        stream->StreamNameLength != defaultNameBytes ||
        std::memcmp(stream->StreamName, defaultStream, defaultNameBytes) != 0)
    {
        error = ERROR_NOT_SUPPORTED;
        return false;
    }
    return true;
}

namespace UnicodeFileOperationsDetail
{
using MoveStreams = std::vector<std::pair<std::wstring, ULONGLONG>>;

inline bool ReadMoveStreams(HANDLE file, MoveStreams& streams, DWORD& error)
{
    alignas(FILE_STREAM_INFO) BYTE buffer[65536]{};
    if (!GetFileInformationByHandleEx(file, FileStreamInfo, buffer, sizeof(buffer)))
    {
        error = GetLastError();
        return false;
    }
    constexpr auto headerBytes = offsetof(FILE_STREAM_INFO, StreamName);
    for (std::size_t offset = 0; offset + headerBytes <= sizeof(buffer);)
    {
        const auto* stream = reinterpret_cast<const FILE_STREAM_INFO*>(buffer + offset);
        const auto nameBytes = stream->StreamNameLength;
        const auto remaining = sizeof(buffer) - offset;
        if (nameBytes == 0 || nameBytes % sizeof(wchar_t) != 0 ||
            nameBytes > remaining - headerBytes || stream->StreamSize.QuadPart < 0)
            break;
        std::wstring name(stream->StreamName, nameBytes / sizeof(wchar_t));
        if (name != L"::$DATA")
            streams.emplace_back(std::move(name), static_cast<ULONGLONG>(stream->StreamSize.QuadPart));
        if (stream->NextEntryOffset == 0)
        {
            std::sort(streams.begin(), streams.end());
            return true;
        }
        if (stream->NextEntryOffset < headerBytes + nameBytes ||
            stream->NextEntryOffset >= remaining || stream->NextEntryOffset % alignof(FILE_STREAM_INFO) != 0)
            break;
        offset += stream->NextEntryOffset;
    }
    error = ERROR_INVALID_DATA;
    return false;
}

inline bool CompareMoveBytes(HANDLE source, HANDLE target, ULONGLONG remaining,
                             const BOOL* cancelRequested, HANDLE resumeEvent, DWORD& error)
{
    constexpr DWORD BufferBytes = 64U * 1024U;
    BYTE sourceBytes[BufferBytes], targetBytes[BufferBytes];
    while (remaining != 0)
    {
        if (cancelRequested != nullptr && *cancelRequested)
        {
            error = ERROR_CANCELLED;
            return false;
        }
        if (resumeEvent != nullptr && WaitForSingleObject(resumeEvent, INFINITE) != WAIT_OBJECT_0)
        {
            error = ERROR_OPERATION_ABORTED;
            return false;
        }
        const DWORD chunk = remaining > BufferBytes ? BufferBytes : static_cast<DWORD>(remaining);
        DWORD fromSource = 0, fromTarget = 0;
        if (!ReadFile(source, sourceBytes, chunk, &fromSource, nullptr) ||
            !ReadFile(target, targetBytes, chunk, &fromTarget, nullptr))
        {
            error = GetLastError();
            return false;
        }
        if (fromSource != chunk || fromTarget != chunk ||
            std::memcmp(sourceBytes, targetBytes, chunk) != 0)
        {
            error = ERROR_CRC;
            return false;
        }
        remaining -= chunk;
    }
    return true;
}
} // namespace UnicodeFileOperationsDetail

// Finalize a Unicode F6 copy only if the original and published target are
// still the exact files observed by the copier. Lock both regular files
// against writes/deletion while comparing their main and named streams, and
// mark the original for deletion by the same verified handle.
// The synchronous clipboard path can borrow its already pinned, readable
// publication handle (FILE_SHARE_READ); it stays owned by the caller.
// This intentionally trades an extra read for no silent data loss in F6.
inline bool TryCompleteUnicodeMoveAfterCopy(
    const Utf16DiskPath& source, const Utf16DiskPath& destination,
    const BY_HANDLE_FILE_INFORMATION& expectedSource,
    const BY_HANDLE_FILE_INFORMATION& expectedTarget, DWORD& error,
    const BOOL* cancelRequested = nullptr, HANDLE resumeEvent = nullptr,
    bool ignoreSourceReadonly = false, HANDLE retainedTarget = INVALID_HANDLE_VALUE)
{
    if (!UnicodeFileOperationsDetail::HasRegularFileIdentity(expectedSource) ||
        !UnicodeFileOperationsDetail::HasRegularFileIdentity(expectedTarget))
    {
        error = ERROR_FILE_INVALID;
        return false;
    }
    if (expectedSource.dwVolumeSerialNumber == expectedTarget.dwVolumeSerialNumber &&
        expectedSource.nFileIndexHigh == expectedTarget.nFileIndexHigh &&
        expectedSource.nFileIndexLow == expectedTarget.nFileIndexLow)
    {
        error = ERROR_INVALID_PARAMETER;
        return false;
    }

    std::wstring sourcePath, targetPath;
    if (!UnicodeFileOperationsDetail::TryGetExtendedPath(source, sourcePath, error) ||
        !UnicodeFileOperationsDetail::TryGetExtendedPath(destination, targetPath, error))
        return false;

    struct HandleGuard
    {
        HANDLE handle = INVALID_HANDLE_VALUE;
        ~HandleGuard() { if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle); }
        explicit HandleGuard(HANDLE value) : handle(value) {}
        HandleGuard(const HandleGuard&) = delete;
        HandleGuard(HandleGuard&& other) noexcept : handle(other.handle)
        {
            other.handle = INVALID_HANDLE_VALUE;
        }
    };
    HandleGuard targetGuard{
        retainedTarget == INVALID_HANDLE_VALUE
            ? CreateFileW(targetPath.c_str(), GENERIC_READ | FILE_READ_ATTRIBUTES,
                          FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                          FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_SEQUENTIAL_SCAN, nullptr)
            : INVALID_HANDLE_VALUE};
    const HANDLE targetFile = retainedTarget == INVALID_HANDLE_VALUE ? targetGuard.handle : retainedTarget;
    if (targetFile == INVALID_HANDLE_VALUE)
    {
        error = GetLastError();
        return false;
    }
    if (retainedTarget != INVALID_HANDLE_VALUE)
    {
        LARGE_INTEGER start{};
        if (!SetFilePointerEx(targetFile, start, nullptr, FILE_BEGIN))
        {
            error = GetLastError();
            return false;
        }
    }
    HandleGuard sourceGuard{
        CreateFileW(sourcePath.c_str(), GENERIC_READ | FILE_READ_ATTRIBUTES | DELETE,
                    FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                    FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_SEQUENTIAL_SCAN, nullptr)};
    if (sourceGuard.handle == INVALID_HANDLE_VALUE)
    {
        error = GetLastError();
        return false;
    }

    BY_HANDLE_FILE_INFORMATION actualSource{}, actualTarget{};
    if (!GetFileInformationByHandle(sourceGuard.handle, &actualSource) ||
        !GetFileInformationByHandle(targetFile, &actualTarget))
    {
        error = GetLastError();
        return false;
    }
    if (!UnicodeFileOperationsDetail::IsSameRegularFile(expectedSource, actualSource) ||
        !UnicodeFileOperationsDetail::IsSameRegularFile(expectedTarget, actualTarget) ||
        actualSource.nFileSizeHigh != actualTarget.nFileSizeHigh ||
        actualSource.nFileSizeLow != actualTarget.nFileSizeLow ||
        actualSource.nFileSizeHigh != expectedSource.nFileSizeHigh ||
        actualSource.nFileSizeLow != expectedSource.nFileSizeLow)
    {
        error = ERROR_FILE_INVALID;
        return false;
    }

    const ULONGLONG bytes =
        (static_cast<ULONGLONG>(actualSource.nFileSizeHigh) << 32) |
        actualSource.nFileSizeLow;
    using namespace UnicodeFileOperationsDetail;
    if (!CompareMoveBytes(sourceGuard.handle, targetFile, bytes,
                          cancelRequested, resumeEvent, error))
        return false;

    // Use capabilities from the opened files, including for single-file F6.
    // Keep named streams locked through source disposition.
    DWORD sourceFlags = 0, targetFlags = 0;
    if (!GetVolumeInformationByHandleW(sourceGuard.handle, nullptr, 0, nullptr, nullptr,
                                       &sourceFlags, nullptr, 0) ||
        !GetVolumeInformationByHandleW(targetFile, nullptr, 0, nullptr, nullptr,
                                       &targetFlags, nullptr, 0))
    {
        error = GetLastError();
        return false;
    }
    std::vector<HandleGuard> streamLocks;
    if ((sourceFlags & targetFlags & FILE_NAMED_STREAMS) != 0)
    {
        try
        {
            MoveStreams sourceStreams, targetStreams;
            if (!ReadMoveStreams(sourceGuard.handle, sourceStreams, error) ||
                !ReadMoveStreams(targetFile, targetStreams, error))
                return false;
            if (sourceStreams != targetStreams)
            {
                error = ERROR_CRC;
                return false;
            }
            streamLocks.reserve(sourceStreams.size() * 2);
            for (const auto& stream : sourceStreams)
            {
                const auto open = [&](const std::wstring& base) {
                    return CreateFileW((base + stream.first).c_str(), GENERIC_READ,
                        FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                        FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
                };
                streamLocks.emplace_back(open(sourcePath));
                const HANDLE from = streamLocks.back().handle;
                if (from == INVALID_HANDLE_VALUE)
                {
                    error = GetLastError();
                    return false;
                }
                streamLocks.emplace_back(open(targetPath));
                const HANDLE to = streamLocks.back().handle;
                if (to == INVALID_HANDLE_VALUE)
                {
                    error = GetLastError();
                    return false;
                }
                if (!CompareMoveBytes(from, to, stream.second, cancelRequested, resumeEvent, error))
                    return false;
            }
            targetStreams.clear();
            MoveStreams currentSourceStreams;
            if (!ReadMoveStreams(sourceGuard.handle, currentSourceStreams, error) ||
                !ReadMoveStreams(targetFile, targetStreams, error))
                return false;
            if (sourceStreams != currentSourceStreams || sourceStreams != targetStreams)
            {
                error = ERROR_CRC;
                return false;
            }
        }
        catch (const std::bad_alloc&)
        {
            error = ERROR_NOT_ENOUGH_MEMORY;
            return false;
        }
    }

    if (cancelRequested != nullptr && *cancelRequested)
    {
        error = ERROR_CANCELLED;
        return false;
    }
    if ((targetFlags & FILE_NAMED_STREAMS) == 0 &&
        !VerifyMoveToStreamlessTarget(sourceGuard.handle, targetFile, error))
        return false;
    if (cancelRequested != nullptr && *cancelRequested)
    {
        error = ERROR_CANCELLED;
        return false;
    }
#ifdef FILE_DISPOSITION_FLAG_IGNORE_READONLY_ATTRIBUTE
    if (ignoreSourceReadonly && (actualSource.dwFileAttributes & FILE_ATTRIBUTE_READONLY) != 0)
    {
        FILE_DISPOSITION_INFO_EX removeReadonly{
            FILE_DISPOSITION_FLAG_DELETE | FILE_DISPOSITION_FLAG_IGNORE_READONLY_ATTRIBUTE};
        constexpr auto dispositionInfoExClass = static_cast<FILE_INFO_BY_HANDLE_CLASS>(21);
        if (!SetFileInformationByHandle(sourceGuard.handle, dispositionInfoExClass,
                                        &removeReadonly, sizeof(removeReadonly)))
        {
            error = GetLastError();
            return false;
        }
        error = ERROR_SUCCESS;
        return true;
    }
#else
    (void)ignoreSourceReadonly;
#endif
    FILE_DISPOSITION_INFO remove{TRUE};
    if (!SetFileInformationByHandle(
            sourceGuard.handle, FileDispositionInfo, &remove, sizeof(remove)))
    {
        error = GetLastError();
        return false;
    }
    error = ERROR_SUCCESS;
    return true;
}

inline bool TryDeleteUnicodeFile(const Utf16DiskPath& file, DWORD& error)
{
    std::wstring path;
    if (!UnicodeFileOperationsDetail::TryGetExtendedPath(file, path, error))
        return false;

    if (!DeleteFileW(path.c_str()))
    {
        error = GetLastError();
        return false;
    }
    error = ERROR_SUCCESS;
    return true;
}
} // namespace Salamander

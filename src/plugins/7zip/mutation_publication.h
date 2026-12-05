// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "../../common/win32_archive_recovery.h"
#include "../../common/win32_long_path.h"
#include "mutation_parents.h"
#include "mutation_dacl.h"
#include <atomic>
#include <cwchar>
#include <new>

namespace Salamander
{
// Observational guard only. A matching unresolved record or a protected
// recovery artifact is never a mutation destination. The directory pins
// prevent normal directory renames, not concurrent record creation.
inline DWORD CheckArchiveMutationRecovery(const std::wstring& extended) noexcept
{
    try
    {
        const auto separator = extended.find_last_of(L'\\');
        if (separator == std::wstring::npos || separator + 1 == extended.size())
            return ERROR_INVALID_NAME;
        ArchiveRecoveryInspection inspection;
        const DWORD error = FindArchiveRecoveryConflict(extended.substr(0, separator + 1),
            [&](const std::wstring& candidate) -> const std::wstring* {
                return ArchiveRecoveryDetail::SamePath(candidate, extended) ? &extended : nullptr;
            }, inspection);
        if (error != ERROR_SUCCESS)
            return error;
        return inspection.State == ArchiveRecoveryState::None ? ERROR_SUCCESS : ERROR_BUSY;
    }
    catch (const std::bad_alloc&)
    {
        return ERROR_NOT_ENOUGH_MEMORY;
    }
    catch (...)
    {
        return ERROR_INVALID_DATA;
    }
}

// Rename the actual retained staging object, never a reopened pathname.
// The destination is still resolved by name: original identity and parent
// directory pinning belong to the next transaction step.
inline DWORD PublishArchiveMutation(HANDLE staging, const WCHAR* target,
                                    bool replaceExisting) noexcept
{
    if (staging == INVALID_HANDLE_VALUE || !target || !*target)
        return ERROR_INVALID_PARAMETER;
    try
    {
        std::wstring extended;
        DWORD error = ERROR_SUCCESS;
        if (!TryMakeExtendedLengthPath(target, extended, error))
            return error;
        auto rename = MakeArchiveNoReplaceRename(extended);
        const BOOLEAN replace = replaceExisting ? TRUE : FALSE;
        memcpy(rename.data() + offsetof(FILE_RENAME_INFO, ReplaceIfExists), &replace, sizeof(replace));
        return RenameArchiveObject(staging, rename);
    }
    catch (const std::bad_alloc&)
    {
        return ERROR_NOT_ENOUGH_MEMORY;
    }
    catch (...)
    {
        return ERROR_INVALID_DATA;
    }
}

// Compatibility entry point for callers that already closed their stage.
// The active 7-Zip mutation route instead retains its CREATE_NEW handle.
inline DWORD PublishArchiveMutation(const WCHAR* staging, const WCHAR* target,
                                    bool replaceExisting) noexcept
{
    if (!staging || !*staging || !target || !*target)
        return ERROR_INVALID_PARAMETER;
    try
    {
        std::wstring extended;
        DWORD error = ERROR_SUCCESS;
        if (!TryMakeExtendedLengthPath(staging, extended, error))
            return error;
        HANDLE handle = CreateFileW(extended.c_str(), DELETE | FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        if (handle == INVALID_HANDLE_VALUE)
            return GetLastError();
        BY_HANDLE_FILE_INFORMATION info{};
        if (!GetFileInformationByHandle(handle, &info))
            error = GetLastError();
        else if ((info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
                 info.nNumberOfLinks != 1)
            error = ERROR_INVALID_DATA;
        else
            error = PublishArchiveMutation(handle, target, replaceExisting);
        CloseHandle(handle);
        return error;
    }
    catch (const std::bad_alloc&)
    {
        return ERROR_NOT_ENOUGH_MEMORY;
    }
    catch (...)
    {
        return ERROR_INVALID_DATA;
    }
}

// A stage is created exclusively, with DELETE access, and is never closed
// and reopened by name between creation, writing, flush and publication.
// The legacy 7-Zip stream receives a duplicate of the same file handle.
class ArchiveMutationOriginal;

class ArchiveMutationStage
{
    friend class ArchiveMutationOriginal;
    HANDLE Handle = INVALID_HANDLE_VALUE;
    bool AuditAccess = false;
    std::wstring Name;
    ArchiveMutationParentPins Parents;
    bool Preserve = false;
    bool Flushed = false;

public:
    ArchiveMutationStage() = default;
    ArchiveMutationStage(const ArchiveMutationStage&) = delete;
    ArchiveMutationStage& operator=(const ArchiveMutationStage&) = delete;
    ~ArchiveMutationStage() { Close(); }

    const std::wstring& Path() const noexcept { return Name; }

    DWORD CreateAt(const WCHAR* path, bool replacement = false) noexcept
    {
        if (Handle != INVALID_HANDLE_VALUE || Preserve)
            return ERROR_INVALID_PARAMETER;
        try
        {
            std::wstring extended;
            DWORD error = ERROR_SUCCESS;
            if (!TryMakeExtendedLengthPath(path, extended, error))
                return error;
            Name = path; // allocate before creating any object
            error = Parents.Open(extended);
            if (error != ERROR_SUCCESS)
                return error;
            // Only replacement stages need to restore security metadata.
            const DWORD access = GENERIC_WRITE | DELETE | FILE_READ_ATTRIBUTES |
                (replacement ? (WRITE_DAC | WRITE_OWNER) : 0u);
            error = MutationDaclDetail::OpenWithAuditAccess(extended.c_str(), access,
                0, CREATE_NEW, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT,
                replacement, Handle, AuditAccess);
            if (error != ERROR_SUCCESS)
            {
                if (Handle != INVALID_HANDLE_VALUE)
                {
                    const DWORD cleanup = Close();
                    if (cleanup != ERROR_SUCCESS)
                        return cleanup;
                }
                Parents.Reset();
                return error;
            }
            return ERROR_SUCCESS;
        }
        catch (const std::bad_alloc&)
        {
            return ERROR_NOT_ENOUGH_MEMORY;
        }
        catch (...)
        {
            return ERROR_INVALID_DATA;
        }
    }

    DWORD CreateForTarget(const WCHAR* target, bool recoveryNames = false) noexcept
    {
        if (!target || !*target || Handle != INVALID_HANDLE_VALUE || Preserve)
            return ERROR_INVALID_PARAMETER;
        try
        {
            const std::wstring path(target);
            const auto separator = path.find_last_of(L'\\');
            if (separator == std::wstring::npos || separator + 1 == path.size())
                return ERROR_INVALID_NAME;
            const auto parent = path.substr(0, separator + 1);
            std::wstring extendedTarget;
            DWORD targetError = ERROR_SUCCESS;
            if (!TryMakeExtendedLengthPath(target, extendedTarget, targetError))
                return targetError;
            ArchiveMutationParentPins targetParents;
            targetError = targetParents.Open(extendedTarget);
            if (targetError != ERROR_SUCCESS)
                return targetError;
            targetError = CheckArchiveMutationRecovery(extendedTarget);
            if (targetError != ERROR_SUCCESS)
                return targetError;
            const DWORD seed = GetTickCount() ^ GetCurrentProcessId();
            // Replacements use the same persistent recovery namespace as
            // extraction; new archives keep the short temporary leaf.
            static std::atomic<unsigned long long> sequence{0};
            for (DWORD i = 0; i != 256; ++i)
            {
                WCHAR leaf[80]{};
                const int length = recoveryNames ?
                    swprintf_s(leaf, _countof(leaf), L".opensal-7z-%08lX-%016llX-%016llX.tmp",
                        static_cast<unsigned long>(GetCurrentProcessId()),
                        static_cast<unsigned long long>(GetTickCount64()), ++sequence) :
                    swprintf_s(leaf, _countof(leaf), L"sal%04lX.tmp",
                        static_cast<unsigned long>((seed + i) & 0xffff));
                if (length <= 0)
                    return ERROR_INVALID_DATA;
                const auto candidate = parent + leaf;
                if (CompareStringOrdinal(candidate.c_str(), -1, target, -1, TRUE) == CSTR_EQUAL)
                    continue;
                const DWORD error = CreateAt(candidate.c_str(), recoveryNames);
                if (error != ERROR_FILE_EXISTS && error != ERROR_ALREADY_EXISTS)
                    return error;
            }
            return ERROR_FILE_EXISTS;
        }
        catch (const std::bad_alloc&)
        {
            return ERROR_NOT_ENOUGH_MEMORY;
        }
        catch (...)
        {
            return ERROR_INVALID_DATA;
        }
    }

    DWORD DuplicateForWriter(HANDLE& writer) const noexcept
    {
        if (Handle == INVALID_HANDLE_VALUE || Preserve || writer != INVALID_HANDLE_VALUE)
            return ERROR_INVALID_PARAMETER;
        HANDLE duplicate = INVALID_HANDLE_VALUE;
        if (!DuplicateHandle(GetCurrentProcess(), Handle, GetCurrentProcess(), &duplicate,
            AuditAccess ? (FILE_GENERIC_WRITE | DELETE | FILE_READ_ATTRIBUTES |
                WRITE_DAC | WRITE_OWNER) : 0u, FALSE,
            AuditAccess ? 0u : DUPLICATE_SAME_ACCESS))
            return GetLastError();
        writer = duplicate;
        return ERROR_SUCCESS;
    }

    // From successful encoding onward, keep the stage even if flush,
    // input-close or publication fails. Flush is not a durability guarantee.
    DWORD Complete() noexcept
    {
        if (Handle == INVALID_HANDLE_VALUE || Preserve)
            return ERROR_INVALID_PARAMETER;
        Preserve = true;
        if (!FlushFileBuffers(Handle))
            return GetLastError();
        Flushed = true;
        return ERROR_SUCCESS;
    }

    DWORD Publish(const WCHAR* target, bool replaceExisting) noexcept
    {
        if (!Flushed)
            return ERROR_INVALID_PARAMETER;
        try
        {
            DWORD error = ERROR_SUCCESS;
            std::wstring extended;
            if (!TryMakeExtendedLengthPath(target, extended, error))
                return error;
            ArchiveMutationParentPins destination;
            error = destination.Open(extended);
            if (error != ERROR_SUCCESS)
                return error;
            if (!Parents.StillOrdinary() || !destination.StillOrdinary())
                return ERROR_ACCESS_DENIED;
            error = CheckArchiveMutationRecovery(extended);
            if (error != ERROR_SUCCESS)
                return error;
            error = PublishArchiveMutation(Handle, target, replaceExisting);
            if (error == ERROR_SUCCESS)
                Flushed = false;
            return error;
        }
        catch (const std::bad_alloc&)
        {
            return ERROR_NOT_ENOUGH_MEMORY;
        }
        catch (...)
        {
            return ERROR_INVALID_DATA;
        }
    }

    DWORD Close() noexcept
    {
        if (Handle == INVALID_HANDLE_VALUE)
        {
            Parents.Reset();
            return ERROR_SUCCESS;
        }
        DWORD error = ERROR_SUCCESS;
        if (!Preserve)
        {
            FILE_DISPOSITION_INFO remove{TRUE};
            if (!SetFileInformationByHandle(Handle, FileDispositionInfo, &remove, sizeof(remove)))
                error = GetLastError();
        }
        if (!CloseHandle(Handle) && error == ERROR_SUCCESS)
            error = GetLastError();
        Handle = INVALID_HANDLE_VALUE;
        AuditAccess = false;
        Flushed = false;
        Parents.Reset();
        return error;
    }
};
} // namespace Salamander

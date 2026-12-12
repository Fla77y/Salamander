// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "mutation_publication.h"
#include "mutation_streams.h"
#include "mutation_dacl.h"
#include "../../common/archive_publication.h"

namespace Salamander
{
// Internal compile-time observation seam. Production supplies a no-op;
// tests can exercise actual filesystem collisions and process termination
// without changing the rename, recovery-record or rollback implementation.
enum class ArchiveMutationCheckpoint
{
    RecordFlushed,
    OriginalMoved,
    BeforeRestore,
    ReplacementPublished,
    OriginalRetired
};

// Own the input object before the decoder opens it. The decoder receives
// a duplicate, not a second pathname lookup. The original is never removed
// by name, and a competing destination is never replaced during publication
// or rollback. Retain the ordinary parent chain, but external namespace
// mappings remain a risk; this is not a power-loss-atomic transaction.
class ArchiveMutationOriginal
{
    HANDLE Handle = INVALID_HANDLE_VALUE;
    bool AuditAccess = false;
    std::wstring Target;
    std::wstring ExtendedTarget;
    ArchiveMutationParentPins Parents;
    std::wstring RecoveryName;
    std::wstring RecordName;
    HANDLE Record = INVALID_HANDLE_VALUE;
    ArchiveReplacementRecovery Recovery;
    bool RecordRetained = false;
    bool Attempted = false;

    // The encoder has finished. Preserve the original's creation timestamp
    // and ordinary visibility/indexing flags on the actual staged object.
    // The replacement is new data: keep its write timestamp and set ARCHIVE.
    // Security metadata is handled separately; filesystem-specific storage attributes remain open.
    DWORD PreserveBasicMetadata(HANDLE staging) const noexcept
    {
        FILE_BASIC_INFO source{};
        if (!GetFileInformationByHandleEx(Handle, FileBasicInfo, &source, sizeof(source)))
            return GetLastError();

        constexpr DWORD preserved = FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM |
            FILE_ATTRIBUTE_NOT_CONTENT_INDEXED;
        FILE_BASIC_INFO update{};
        update.CreationTime = source.CreationTime;
        update.FileAttributes = (source.FileAttributes & preserved) | FILE_ATTRIBUTE_ARCHIVE;
        // Zero access/write/change timestamps leave the stage's values alone.
        if (!SetFileInformationByHandle(staging, FileBasicInfo, &update, sizeof(update)))
            return GetLastError();

        FILE_BASIC_INFO actual{};
        if (!GetFileInformationByHandleEx(staging, FileBasicInfo, &actual, sizeof(actual)))
            return GetLastError();
        if ((source.CreationTime.QuadPart != 0 &&
             actual.CreationTime.QuadPart != source.CreationTime.QuadPart) ||
            (actual.FileAttributes & (preserved | FILE_ATTRIBUTE_ARCHIVE)) != update.FileAttributes)
            return ERROR_INVALID_DATA;

        // Finish and flush metadata before creating the recovery intent or
        // moving the original. Failure leaves the original and completed stage.
        return FlushFileBuffers(staging) ? ERROR_SUCCESS : GetLastError();
    }

    DWORD CloseRecord(bool preserve) noexcept
    {
        if (Record == INVALID_HANDLE_VALUE)
            return ERROR_SUCCESS;
        const DWORD error = CloseArchiveRecoveryRecord(Record, preserve);
        RecordRetained = preserve || error != ERROR_SUCCESS;
        return error;
    }

public:
    ArchiveMutationOriginal() = default;
    ArchiveMutationOriginal(const ArchiveMutationOriginal&) = delete;
    ArchiveMutationOriginal& operator=(const ArchiveMutationOriginal&) = delete;

    ~ArchiveMutationOriginal()
    {
        CloseRecord(Recovery.OriginalAtRecoveryPath);
        if (Handle != INVALID_HANDLE_VALUE)
            CloseHandle(Handle);
    }

    bool NeedsRecovery() const noexcept { return Recovery.OriginalAtRecoveryPath || RecordRetained; }
    const std::wstring& RecoveryPath() const noexcept { return RecoveryName; }
    const std::wstring& RecordPath() const noexcept { return RecordName; }

    DWORD Open(const WCHAR* path) noexcept
    {
        if (Handle != INVALID_HANDLE_VALUE || Attempted || !path || !*path)
            return ERROR_INVALID_PARAMETER;
        try
        {
            DWORD error = ERROR_SUCCESS;
            if (!TryMakeExtendedLengthPath(path, ExtendedTarget, error))
                return error;
            Target = path;
            error = Parents.Open(ExtendedTarget);
            if (error != ERROR_SUCCESS)
                return error;
            error = CheckArchiveMutationRecovery(ExtendedTarget);
            if (error != ERROR_SUCCESS)
            {
                Parents.Reset();
                return error;
            }
            error = MutationDaclDetail::OpenWithAuditAccess(ExtendedTarget.c_str(),
                GENERIC_READ | DELETE, FILE_SHARE_READ, OPEN_EXISTING,
                FILE_FLAG_OPEN_REPARSE_POINT, true, Handle, AuditAccess);
            if (error != ERROR_SUCCESS)
            {
                if (Handle != INVALID_HANDLE_VALUE)
                    CloseHandle(Handle);
                Handle = INVALID_HANDLE_VALUE;
                AuditAccess = false;
                Parents.Reset();
                return error;
            }
            BY_HANDLE_FILE_INFORMATION info{};
            if (!GetFileInformationByHandle(Handle, &info))
                error = GetLastError();
            else if ((info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
                info.nNumberOfLinks != 1 || !(info.nFileIndexHigh || info.nFileIndexLow))
                error = ERROR_NOT_SUPPORTED;
            else if (info.dwFileAttributes & FILE_ATTRIBUTE_READONLY)
                error = ERROR_ACCESS_DENIED;
            if (error != ERROR_SUCCESS)
            {
                CloseHandle(Handle);
                Handle = INVALID_HANDLE_VALUE;
                Parents.Reset();
            }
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

    DWORD DuplicateForReader(HANDLE& reader) const noexcept
    {
        if (Handle == INVALID_HANDLE_VALUE || Attempted || reader != INVALID_HANDLE_VALUE)
            return ERROR_INVALID_PARAMETER;
        HANDLE duplicate = INVALID_HANDLE_VALUE;
        if (!DuplicateHandle(GetCurrentProcess(), Handle, GetCurrentProcess(), &duplicate,
            AuditAccess ? (FILE_GENERIC_READ | DELETE) : 0u, FALSE,
            AuditAccess ? 0u : DUPLICATE_SAME_ACCESS))
            return GetLastError();
        reader = duplicate;
        return ERROR_SUCCESS;
    }

    DWORD Replace(ArchiveMutationStage& stage) noexcept
    {
        const DWORD error = ReplaceWithCheckpoint(stage, [](ArchiveMutationCheckpoint) noexcept {});
        return MutationDaclDetail::Trace("Replace", error);
    }

    template<class Checkpoint>
    DWORD ReplaceWithCheckpoint(ArchiveMutationStage& stage, Checkpoint checkpoint) noexcept
    {
        static_assert(noexcept(checkpoint(ArchiveMutationCheckpoint::RecordFlushed)),
            "mutation checkpoint must not throw");
        if (Handle == INVALID_HANDLE_VALUE || Attempted || !stage.Flushed ||
            stage.Handle == INVALID_HANDLE_VALUE)
            return ERROR_INVALID_PARAMETER;
        Attempted = true;
        try
        {
            const auto slash = Target.find_last_of(L'\\');
            const auto stageSlash = stage.Name.find_last_of(L'\\');
            if (slash == std::wstring::npos || stageSlash != slash ||
                Target.compare(0, slash + 1, stage.Name, 0, slash + 1) != 0 ||
                stage.Name.compare(stageSlash + 1, 12, L".opensal-7z-") != 0)
                return ERROR_INVALID_NAME;
            const std::wstring recovery = stage.Name + L".previous";
            const std::wstring record = stage.Name + L".record";
            DWORD error = ERROR_SUCCESS;
            std::wstring extendedStage;
            if (!TryMakeExtendedLengthPath(stage.Name.c_str(), extendedStage, error) ||
                !TryMakeExtendedLengthPath(recovery.c_str(), RecoveryName, error) ||
                !TryMakeExtendedLengthPath(record.c_str(), RecordName, error))
                return error;

            if (!Parents.StillOrdinary() || !stage.Parents.StillOrdinary())
                return ERROR_ACCESS_DENIED;

            error = CheckArchiveMutationRecovery(ExtendedTarget);
            if (error != ERROR_SUCCESS)
                return error;

            error = MutationDaclDetail::Trace("archive ADS preservation",
                PreserveArchiveNamedStreams(Handle, stage.Handle));
            if (error != ERROR_SUCCESS)
                return error;

            error = PreserveArchiveSecurity(Handle, stage.Handle, AuditAccess, stage.AuditAccess);
            if (error != ERROR_SUCCESS)
                return error;

            error = PreserveBasicMetadata(stage.Handle);
            if (error != ERROR_SUCCESS)
                return error;

            // Allocate all buffers, then persist the intent before moving
            // the original. The record is not a commit marker or authority
            // for a later process to mutate anything by name.
            auto backupRename = MakeArchiveNoReplaceRename(RecoveryName);
            auto targetRename = MakeArchiveNoReplaceRename(ExtendedTarget);
            error = CreateArchiveRecoveryRecord(RecordName, ExtendedTarget,
                extendedStage, RecoveryName, Handle, stage.Handle, Record);
            if (error != ERROR_SUCCESS)
            {
                const DWORD cleanup = CloseRecord(false);
                return cleanup != ERROR_SUCCESS ? cleanup : error;
            }

            checkpoint(ArchiveMutationCheckpoint::RecordFlushed);
            error = Recovery.Publish(
                [&]() { return RenameArchiveObject(Handle, backupRename); },
                [&]() {
                    checkpoint(ArchiveMutationCheckpoint::OriginalMoved);
                    return RenameArchiveObject(stage.Handle, targetRename);
                },
                [&]() {
                    checkpoint(ArchiveMutationCheckpoint::BeforeRestore);
                    return RenameArchiveObject(Handle, targetRename);
                });
            if (error != ERROR_SUCCESS)
            {
                const DWORD cleanup = CloseRecord(Recovery.OriginalAtRecoveryPath);
                return cleanup != ERROR_SUCCESS ? cleanup : error;
            }

            // The staged object is at the final name. Only now is the
            // retained original eligible for retirement. A retirement error
            // preserves both the recovery object and its record.
            stage.Flushed = false;
            checkpoint(ArchiveMutationCheckpoint::ReplacementPublished);
            error = Recovery.Retire([&]() -> DWORD {
                FILE_DISPOSITION_INFO remove{TRUE};
                return SetFileInformationByHandle(Handle, FileDispositionInfo, &remove,
                    sizeof(remove)) ? ERROR_SUCCESS : GetLastError();
            });
            if (error != ERROR_SUCCESS)
            {
                CloseRecord(true);
                return error;
            }

            if (!CloseHandle(Handle))
            {
                error = GetLastError();
                CloseRecord(true);
                return error;
            }
            Handle = INVALID_HANDLE_VALUE;
            checkpoint(ArchiveMutationCheckpoint::OriginalRetired);
            return CloseRecord(false);
        }
        catch (const std::bad_alloc&)
        {
            CloseRecord(Recovery.OriginalAtRecoveryPath);
            return ERROR_NOT_ENOUGH_MEMORY;
        }
        catch (...)
        {
            CloseRecord(Recovery.OriginalAtRecoveryPath);
            return ERROR_INVALID_DATA;
        }
    }
};
} // namespace Salamander

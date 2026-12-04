// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

namespace Salamander
{
// One approved original, owned by its retained handle. A failed restore
// leaves it at the recovery name; only an explicit successful retirement
// clears that obligation after publication.
struct ArchiveReplacementRecovery
{
    bool OriginalAtRecoveryPath = false;

    template <class MoveOriginal, class PublishStaging, class RestoreOriginal>
    auto Publish(MoveOriginal moveOriginal, PublishStaging publishStaging,
                 RestoreOriginal restoreOriginal) -> decltype(moveOriginal())
    {
        const auto moveError = moveOriginal();
        if (moveError)
            return moveError;
        OriginalAtRecoveryPath = true;
        const auto publicationError = publishStaging();
        if (!publicationError)
            return publicationError;
        const auto restoreError = restoreOriginal();
        if (!restoreError)
            OriginalAtRecoveryPath = false;
        return restoreError ? restoreError : publicationError;
    }

    template <class RestoreOriginal>
    auto Restore(RestoreOriginal restoreOriginal) -> decltype(restoreOriginal())
    {
        using Error = decltype(restoreOriginal());
        if (!OriginalAtRecoveryPath)
            return Error{};
        const auto error = restoreOriginal();
        if (!error)
            OriginalAtRecoveryPath = false;
        return error;
    }

    template <class DiscardOriginal>
    auto Retire(DiscardOriginal discardOriginal) -> decltype(discardOriginal())
    {
        using Error = decltype(discardOriginal());
        if (!OriginalAtRecoveryPath)
            return Error{};
        const auto error = discardOriginal();
        if (!error)
            OriginalAtRecoveryPath = false;
        return error;
    }
};

// A successful individual rename is NOT a successful batch. Retire originals
// only after every file and directory metadata operation has succeeded.
// This also leaves recovery obligations intact if a publication throws.
template <class PublishFiles, class PublishMetadata, class RetireOriginals>
auto CompleteArchivePublication(PublishFiles publishFiles, PublishMetadata publishMetadata,
                                RetireOriginals retireOriginals) -> decltype(publishFiles())
{
    const auto filesError = publishFiles();
    if (filesError)
        return filesError;
    const auto metadataError = publishMetadata();
    if (metadataError)
        return metadataError;
    return retireOriginals();
}
// Undo only objects still owned by the publication. Moving the staged
// object away must succeed before restoring its original with no-replace.
// On restore failure keep the original's recovery obligation intact.
template <class Count, class MoveStaging, class RestoreOriginal>
auto RollbackPublishedArchiveFile(bool& published, Count& count,
                                  ArchiveReplacementRecovery& recovery,
                                  MoveStaging moveStaging, RestoreOriginal restoreOriginal)
    -> decltype(moveStaging())
{
    using Error = decltype(moveStaging());
    if (!published)
        return Error{};
    const auto error = moveStaging();
    if (error)
        return error;
    published = false;
    --count;
    return recovery.Restore(restoreOriginal);
}

// Before retirement, any failed publication (including an exception)
// triggers best-effort rollback. Once retirement starts, earlier originals
// may have been discarded; never roll back completed new files then.
template <class PublishFiles, class PublishMetadata, class RetireOriginals, class Rollback>
auto CompleteArchivePublicationWithRollback(PublishFiles publishFiles, PublishMetadata publishMetadata,
                                            RetireOriginals retireOriginals, Rollback rollback)
    -> decltype(publishFiles())
{
    // Keep the tested publication/retirement phase ordering in one place.
    // Once retirement starts, no later exception may trigger rollback.
    bool retirementStarted = false;
    decltype(publishFiles()) error{};
    try
    {
        error = CompleteArchivePublication(publishFiles, publishMetadata, [&]() {
            retirementStarted = true;
            return retireOriginals();
        });
    }
    catch (...)
    {
        if (!retirementStarted)
            rollback();
        throw;
    }
    if (error && !retirementStarted)
        rollback();
    return error;
}
} // namespace Salamander

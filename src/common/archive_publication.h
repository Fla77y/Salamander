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
} // namespace Salamander

// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <windows.h>

namespace Salamander
{
// The caller has completed and closed the staged archive. Both names must
// be on the same volume; deliberately do not allow copy/delete fallback.
// Never unlink the destination first. On error the caller must not delete
// the completed staging name, and must report it for manual inspection.
// This is a pathname-based publication, not an identity-pinned transaction
// or a promise of power-loss durability.
inline DWORD PublishArchiveMutation(const WCHAR* staging, const WCHAR* target,
                                    bool replaceExisting) noexcept
{
    if (!staging || !*staging || !target || !*target)
        return ERROR_INVALID_PARAMETER;
    const DWORD flags = MOVEFILE_WRITE_THROUGH |
        (replaceExisting ? MOVEFILE_REPLACE_EXISTING : 0);
    if (MoveFileExW(staging, target, flags))
        return ERROR_SUCCESS;
    const DWORD error = GetLastError();
    return error != ERROR_SUCCESS ? error : ERROR_GEN_FAILURE;
}
} // namespace Salamander

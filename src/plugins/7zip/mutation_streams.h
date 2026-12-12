// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "../../common/win32_named_streams.h"

namespace Salamander
{
namespace MutationStreamsDetail = NamedStreamsDetail;


// Called only after encoding and before any recovery intent or rename.
// Do not weaken the main handles' sharing or replace either object by name.
inline DWORD PreserveArchiveNamedStreams(HANDLE original, HANDLE staging)
{
    using namespace MutationStreamsDetail;
    DWORD flags = 0;
    if (!GetVolumeInformationByHandleW(original, nullptr, 0, nullptr, nullptr,
        &flags, nullptr, 0))
        return GetLastError();
    if (!(flags & FILE_NAMED_STREAMS))
        return ERROR_SUCCESS;

    Inventory expected;
    DWORD error = Query(original, expected);
    if (error != ERROR_SUCCESS)
        return error;
    Inventory before;
    error = Query(staging, before);
    if (error != ERROR_SUCCESS)
        return error;
    if (!before.empty())
        return ERROR_ALREADY_EXISTS;
    if (expected.empty())
        return ERROR_SUCCESS;

    FILETIME writeTime{};
    LARGE_INTEGER size{}, zero{};
    if (!GetFileTime(staging, nullptr, nullptr, &writeTime) ||
        !GetFileSizeEx(staging, &size) ||
        !SetFilePointerEx(original, zero, nullptr, FILE_BEGIN))
        return GetLastError();

    // Archive staging holds DELETE access for later handle-based rename.
    // Only the transient ADS handle needs FILE_SHARE_DELETE; never loosen
    // sharing on the retained original or staging base handle.
    error = Copy(original, staging, expected, true);
    if (error != ERROR_SUCCESS)
        return error;
    Inventory sourceAfter, stagedAfter;
    error = Query(original, sourceAfter);
    if (error != ERROR_SUCCESS)
        return error;
    error = Query(staging, stagedAfter);
    if (error != ERROR_SUCCESS)
        return error;
    LARGE_INTEGER actualSize{};
    if (!GetFileSizeEx(staging, &actualSize))
        return GetLastError();
    if (sourceAfter != expected || stagedAfter != expected ||
        actualSize.QuadPart != size.QuadPart)
        return ERROR_INVALID_DATA;

    // ADS writes can change the file-wide write time. Keep the timestamp
    // of the encoded archive, then let the existing metadata step flush.
    return SetFileTime(staging, nullptr, nullptr, &writeTime) ?
        ERROR_SUCCESS : GetLastError();
}
} // namespace Salamander

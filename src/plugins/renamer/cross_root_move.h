// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "../../common/win32_unicode_file_ops.h"
#include "../../common/worker_delete_paths.h"

namespace RenamerWide
{
inline bool FileHasNoNamedStreams(HANDLE file, DWORD& error)
{
    DWORD flags;
    if (!GetVolumeInformationByHandleW(file, nullptr, 0, nullptr, nullptr, &flags, nullptr, 0))
    {
        error = GetLastError();
        return false;
    }
    if ((flags & FILE_NAMED_STREAMS) != 0)
    {
        Salamander::UnicodeFileOperationsDetail::MoveStreams streams;
        if (!Salamander::UnicodeFileOperationsDetail::ReadMoveStreams(file, streams, error))
            return false;
        if (!streams.empty())
        {
            error = ERROR_NOT_SUPPORTED;
            return false;
        }
    }
    error = ERROR_SUCCESS;
    return true;
}

inline bool MoveAcrossRootsToNewFile(const wchar_t* sourceName, const wchar_t* targetName,
                                    bool& copied, DWORD& error)
try
{
    using namespace Salamander;
    using namespace Salamander::UnicodeFileOperationsDetail;
    copied = false;
    Utf16DiskPath source, target;
    Utf16PathError pathError;
    const std::wstring from(sourceName), to(targetName);
    if (!Utf16DiskPath::TryCreateAbsolute(std::u16string(from.begin(), from.end()), source, pathError) ||
        !Utf16DiskPath::TryCreateAbsolute(std::u16string(to.begin(), to.end()), target, pathError))
    {
        error = ERROR_INVALID_NAME;
        return false;
    }
    std::wstring sourcePath, targetPath;
    if (!TryGetExtendedPath(source, sourcePath, error) || !TryGetExtendedPath(target, targetPath, error))
        return false;
    if (GetFileAttributesW(targetPath.c_str()) != INVALID_FILE_ATTRIBUTES)
    {
        error = ERROR_FILE_EXISTS;
        return false;
    }
    error = GetLastError();
    if (error != ERROR_FILE_NOT_FOUND)
        return false;

    WorkerDeleteDetail::Handle sourceLock;
    sourceLock.Value = CreateFileW(sourcePath.c_str(), GENERIC_READ, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (sourceLock.Value == INVALID_HANDLE_VALUE)
    {
        error = GetLastError();
        return false;
    }
    BY_HANDLE_FILE_INFORMATION sourceId{};
    if (!WorkerDeleteDetail::ReadIdentity(sourceLock.Value, sourceId, error))
        return false;
    if (!HasRegularFileIdentity(sourceId))
    {
        error = ERROR_NOT_SUPPORTED;
        return false;
    }

    const auto slash = targetPath.find_last_of(L'\\');
    const std::wstring parent = targetPath.substr(0, slash == 6 ? 7 : slash);
    WorkerDeleteDetail::Handle targetDirectory;
    targetDirectory.Value = CreateFileW(parent.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (targetDirectory.Value == INVALID_HANDLE_VALUE)
    {
        error = GetLastError();
        return false;
    }
    BY_HANDLE_FILE_INFORMATION parentId{};
    if (!WorkerDeleteDetail::ReadIdentity(targetDirectory.Value, parentId, error))
        return false;
    if ((parentId.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) !=
        FILE_ATTRIBUTE_DIRECTORY)
    {
        error = ERROR_NOT_SUPPORTED;
        return false;
    }
    DWORD sourceFlags, targetFlags;
    if (!GetVolumeInformationByHandleW(sourceLock.Value, nullptr, 0, nullptr, nullptr, &sourceFlags, nullptr, 0) ||
        !GetVolumeInformationByHandleW(targetDirectory.Value, nullptr, 0, nullptr, nullptr, &targetFlags, nullptr, 0))
    {
        error = GetLastError();
        return false;
    }
    if ((targetFlags & FILE_NAMED_STREAMS) == 0 &&
        !VerifyMoveToStreamlessTarget(sourceLock.Value, targetDirectory.Value, error))
        return false;

    WorkerDeleteDetail::Handle published;
    if (!TryCopyUnicodeFileNoOverwrite(source, target, error, &sourceId, &published.Value))
        return false;
    copied = true;
    BY_HANDLE_FILE_INFORMATION targetId{};
    if (!WorkerDeleteDetail::ReadIdentity(published.Value, targetId, error))
        return false;
    published.Reset();
    sourceLock.Reset();
    return TryCompleteUnicodeMoveAfterCopy(source, target, sourceId, targetId, error,
        nullptr, nullptr, (sourceFlags & targetFlags & FILE_NAMED_STREAMS) != 0, true);
}
catch (const std::bad_alloc&)
{
    error = ERROR_NOT_ENOUGH_MEMORY;
    return false;
}
} // namespace RenamerWide

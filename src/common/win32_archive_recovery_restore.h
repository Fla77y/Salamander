// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "win32_archive_recovery.h"
#include "utf16_disk_path.h"

namespace Salamander
{
// A deliberately limited, explicit first recovery action. A v1 record is
// untrusted: the caller selects both paths independently and must obtain
// affirmative consent for this exact rename, not consent to retry extraction.
// Neither the staging file nor the record is removed by this operation.
struct ArchiveRecoveryRestorePlan
{
    std::wstring Target, Record, Original, Staging, VolumeTarget;
};

namespace ArchiveRecoveryRestoreDetail
{
using namespace ArchiveRecoveryDetail;

struct DirectoryPins
{
    std::vector<HANDLE> Handles;
    ~DirectoryPins()
    {
        for (auto handle : Handles)
            if (handle != INVALID_HANDLE_VALUE)
                CloseHandle(handle);
    }
    DirectoryPins() = default;
    DirectoryPins(const DirectoryPins&) = delete;
    DirectoryPins& operator=(const DirectoryPins&) = delete;

    DWORD Pin(const std::wstring& path)
    {
        Handles.push_back(INVALID_HANDLE_VALUE);
        auto& handle = Handles.back();
        handle = CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ, nullptr, OPEN_EXISTING,
            FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        if (handle == INVALID_HANDLE_VALUE)
            return GetLastError();
        BY_HANDLE_FILE_INFORMATION info{};
        if (!GetFileInformationByHandle(handle, &info))
            return GetLastError();
        if (!(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
            (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
            return ERROR_ACCESS_DENIED;
        return ERROR_SUCCESS;
    }

    bool StillOrdinary() const noexcept
    {
        for (auto handle : Handles)
        {
            BY_HANDLE_FILE_INFORMATION info{};
            if (!GetFileInformationByHandle(handle, &info) ||
                !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
                (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
                return false;
        }
        return true;
    }
};

inline bool LocalFilePath(const std::wstring& path)
{
    if (path.size() <= 7 || path.compare(0, 4, L"\\\\?\\") != 0 ||
        path[5] != L':' || path[6] != L'\\' || path.back() == L'\\')
        return false;
    Utf16DiskPath validated;
    Utf16PathError error;
    return Utf16DiskPath::TryCreateAbsolute(
        std::u16string(path.begin() + 4, path.end()), validated, error);
}

inline DWORD VolumeRoot(const std::wstring& drive, std::wstring& volume)
{
    if (GetDriveTypeW(drive.c_str()) != DRIVE_FIXED)
        return ERROR_NOT_SUPPORTED;
    WCHAR name[64]{};
    if (!GetVolumeNameForVolumeMountPointW(drive.c_str(), name,
        static_cast<DWORD>(sizeof(name) / sizeof(name[0]))))
        return GetLastError();
    volume = name;
    // Accept only a volume GUID root, not a drive mapping or a mount path.
    if (volume.compare(0, 11, L"\\\\?\\Volume{") != 0 ||
        volume.size() != 49 || volume[47] != L'}' || volume[48] != L'\\')
        return ERROR_INVALID_NAME;
    WCHAR filesystem[32]{};
    if (!GetVolumeInformationW(volume.c_str(), nullptr, 0, nullptr, nullptr,
        nullptr, filesystem, static_cast<DWORD>(sizeof(filesystem) / sizeof(filesystem[0]))))
        return GetLastError();
    return std::wstring_view(filesystem) == L"NTFS" ? ERROR_SUCCESS : ERROR_NOT_SUPPORTED;
}

inline bool FileIdentity(HANDLE handle, BY_HANDLE_FILE_INFORMATION& info)
{
    return GetFileType(handle) == FILE_TYPE_DISK &&
        GetFileInformationByHandle(handle, &info) && OrdinarySingleLink(info);
}

inline bool Matches(HANDLE handle, const RecordFields& fields, bool original)
{
    BY_HANDLE_FILE_INFORMATION info{};
    return FileIdentity(handle, info) &&
        ArchiveRecoveryIdentity(info) == (original ? fields.OldIdentity : fields.NewIdentity);
}
} // namespace ArchiveRecoveryRestoreDetail

// Local fixed NTFS only; no automatic recovery, cleanup, replacement of an
// occupied target, or durability/record-authenticity guarantee. The supplied
// confirmation callback must show the exact paths (including VolumeTarget),
// obtain explicit consent, and not close or mutate recovery objects. All
// directory and file handles remain pinned during confirmation and rename.
template<class Confirm>
DWORD RestoreMissingArchiveOriginal(const std::wstring& target,
    const std::wstring& record, Confirm confirm)
{
    using namespace ArchiveRecoveryDetail;
    using namespace ArchiveRecoveryRestoreDetail;
    if (!LocalFilePath(target) || !LocalFilePath(record))
        return ERROR_INVALID_NAME;
    const auto parentEnd = target.find_last_of(L'\\') + 1;
    const std::wstring parent = target.substr(0, parentEnd);
    if (record.compare(0, parentEnd, parent) != 0 ||
        !IsRecordName(std::wstring_view(record).substr(parentEnd)))
        return ERROR_INVALID_NAME;
    const auto leaf = std::wstring_view(target).substr(parentEnd);
    constexpr std::wstring_view reserved = L".opensal-7z-";
    if (leaf.size() >= reserved.size() && SamePath(leaf.substr(0, reserved.size()), reserved))
        return ERROR_INVALID_NAME;

    const std::wstring drive = target.substr(4, 3);
    std::wstring volume;
    DWORD error = VolumeRoot(drive, volume);
    if (error != ERROR_SUCCESS)
        return error;
    DirectoryPins pins;
    error = pins.Pin(volume);
    if (error != ERROR_SUCCESS)
        return error;
    // Resolve every component on the same GUID volume, rejecting reparse
    // directories and retaining non-delete-sharing handles to the root.
    for (std::size_t start = 7; start < parentEnd; )
    {
        const auto end = parent.find(L'\\', start);
        error = pins.Pin(volume + parent.substr(7, end - 7));
        if (error != ERROR_SUCCESS)
            return error;
        start = end + 1;
    }
    const std::wstring boundParent = volume + parent.substr(7);
    const std::wstring boundTarget = boundParent + std::wstring(leaf);
    const std::wstring boundRecord = boundParent + record.substr(parentEnd);
    const std::wstring boundStage = boundRecord.substr(0, boundRecord.size() - 7);
    const std::wstring boundOriginal = boundStage + L".previous";
    if (boundOriginal.size() >= 32767 || boundTarget.size() >= 32767)
        return ERROR_FILENAME_EXCED_RANGE;

    const std::wstring stage = record.substr(0, record.size() - 7);
    const std::wstring original = stage + L".previous";
    const ReadHandle recordPin(CreateFileW(boundRecord.c_str(), GENERIC_READ, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
    if (recordPin.Value == INVALID_HANDLE_VALUE)
        return GetLastError();
    BY_HANDLE_FILE_INFORMATION recordInfo{};
    if (!FileIdentity(recordPin.Value, recordInfo))
        return ERROR_FILE_INVALID;
    std::wstring text;
    RecordFields fields;
    // Exact paths are required here, rather than the observational
    // case-insensitive lookup used by conflict detection.
    if (!ReadRecord(boundRecord, text) || !ParseRecord(text, fields) ||
        fields.Target != target || fields.Staging != stage || fields.Recovery != original)
        return ERROR_INVALID_DATA;

    const ReadHandle stagePin(CreateFileW(boundStage.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
    if (stagePin.Value == INVALID_HANDLE_VALUE)
        return GetLastError();
    const ReadHandle originalPin(CreateFileW(boundOriginal.c_str(), FILE_READ_ATTRIBUTES | DELETE,
        FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
    if (originalPin.Value == INVALID_HANDLE_VALUE)
        return GetLastError();
    if (!Matches(stagePin.Value, fields, false) || !Matches(originalPin.Value, fields, true))
        return ERROR_FILE_INVALID;
    if (Observe(boundTarget, fields) != Object::Absent)
        return ERROR_FILE_EXISTS;

    auto rename = MakeArchiveNoReplaceRename(boundTarget);
    const ArchiveRecoveryRestorePlan plan{target, record, original, stage, boundTarget};
    if (!confirm(plan))
        return ERROR_CANCELLED;

    std::wstring currentVolume, currentText;
    error = VolumeRoot(drive, currentVolume);
    if (error != ERROR_SUCCESS)
        return error;
    if (!SamePath(volume, currentVolume) || !pins.StillOrdinary() ||
        !ReadRecord(boundRecord, currentText) ||
        currentText != text || !FileIdentity(recordPin.Value, recordInfo) ||
        !Matches(stagePin.Value, fields, false) || !Matches(originalPin.Value, fields, true))
        return ERROR_FILE_INVALID;
    if (Observe(boundTarget, fields) != Object::Absent)
        return ERROR_FILE_EXISTS;
    // No-replace handle rename is the only mutating operation. In particular,
    // a foreign target appearing after the check cannot be overwritten.
    return RenameArchiveObject(originalPin.Value, rename);
}
} // namespace Salamander

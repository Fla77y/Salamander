// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "win32_archive_recovery_restore.h"

namespace Salamander
{
// Preserve both artifacts, rather than deleting data based on an untrusted
// V1 record. Move the record to an explicitly chosen sibling name only
// after the original is back at its target. The staging file remains intact.
// The caller must independently choose the archival record name and consent.
template<class Confirm>
DWORD ArchiveResolvedRecoveryRecord(const std::wstring& target,
    const std::wstring& record, const std::wstring& archivedRecord, Confirm confirm)
{
    using namespace ArchiveRecoveryDetail;
    using namespace ArchiveRecoveryRestoreDetail;
    if (!LocalFilePath(target) || !LocalFilePath(record) || !LocalFilePath(archivedRecord))
        return ERROR_INVALID_NAME;
    const auto end = target.find_last_of(L'\\') + 1;
    const auto parent = target.substr(0, end);
    if (record.compare(0, end, parent) != 0 ||
        archivedRecord.compare(0, end, parent) != 0 ||
        !IsRecordName(std::wstring_view(record).substr(end)) ||
        archivedRecord != record + L".resolved")
        return ERROR_INVALID_NAME;
    constexpr std::wstring_view reserved = L".opensal-7z-";
    const auto leaf = std::wstring_view(target).substr(end);
    if (leaf.size() >= reserved.size() && SamePath(leaf.substr(0, reserved.size()), reserved))
        return ERROR_INVALID_NAME;

    const auto drive = target.substr(4, 3);
    std::wstring volume;
    DWORD error = VolumeRoot(drive, volume);
    if (error != ERROR_SUCCESS) return error;
    DirectoryPins pins;
    error = pins.Pin(volume);
    if (error != ERROR_SUCCESS) return error;
    for (std::size_t start = 7; start < end;)
    {
        const auto next = parent.find(L'\\', start);
        error = pins.Pin(volume + parent.substr(7, next - 7));
        if (error != ERROR_SUCCESS) return error;
        start = next + 1;
    }
    const auto bound = [&](const std::wstring& path) { return volume + path.substr(7); };
    const auto stage = record.substr(0, record.size() - 7);
    const auto backup = stage + L".previous";
    const auto destination = bound(archivedRecord);
    if (destination.size() >= 32767 || bound(target).size() >= 32767)
        return ERROR_FILENAME_EXCED_RANGE;

    // Read through the same retained handle that will be renamed.
    const ReadHandle pin(CreateFileW(bound(record).c_str(), GENERIC_READ | DELETE,
        FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
    if (pin.Value == INVALID_HANDLE_VALUE) return GetLastError();
    BY_HANDLE_FILE_INFORMATION info{};
    LARGE_INTEGER size{};
    if (!FileIdentity(pin.Value, info) || !GetFileSizeEx(pin.Value, &size) ||
        size.QuadPart <= 0 || size.QuadPart > 2 * (3 * 32767 + 512) ||
        size.QuadPart % sizeof(WCHAR) != 0)
        return ERROR_INVALID_DATA;
    std::wstring text(static_cast<std::size_t>(size.QuadPart) / sizeof(WCHAR), L'\0');
    DWORD read = 0;
    const DWORD bytes = static_cast<DWORD>(size.QuadPart);
    if (!ReadFile(pin.Value, text.data(), bytes, &read, nullptr) || read != bytes)
        return ERROR_INVALID_DATA;
    RecordFields fields;
    if (!ParseRecord(text, fields) || fields.Target != target ||
        fields.Staging != stage || fields.Recovery != backup)
        return ERROR_INVALID_DATA;
    const ReadHandle original(CreateFileW(bound(target).c_str(), FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
    const ReadHandle incoming(CreateFileW(bound(stage).c_str(), FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
    if (original.Value == INVALID_HANDLE_VALUE || incoming.Value == INVALID_HANDLE_VALUE ||
        !Matches(original.Value, fields, true) || !Matches(incoming.Value, fields, false))
        return ERROR_FILE_INVALID;
    if (Observe(bound(backup), fields) != Object::Absent ||
        Observe(destination, fields) != Object::Absent)
        return ERROR_FILE_EXISTS;
    auto rename = MakeArchiveNoReplaceRename(destination);
    if (!confirm(target, stage, record, archivedRecord, destination))
        return ERROR_CANCELLED;
    std::wstring current;
    error = VolumeRoot(drive, current);
    if (error != ERROR_SUCCESS) return error;
    if (!SamePath(volume, current) || !pins.StillOrdinary() ||
        !FileIdentity(pin.Value, info) || !Matches(original.Value, fields, true) ||
        !Matches(incoming.Value, fields, false))
        return ERROR_FILE_INVALID;
    if (Observe(bound(backup), fields) != Object::Absent ||
        Observe(destination, fields) != Object::Absent)
        return ERROR_FILE_EXISTS;
    return RenameArchiveObject(pin.Value, rename);
}
} // namespace Salamander

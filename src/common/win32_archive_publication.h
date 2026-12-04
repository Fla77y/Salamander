// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <windows.h>
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>

namespace Salamander
{
// Allocate before publishing any final name. No replacement flag or
// root handle is supplied; the exact retained file handle is the source.
inline std::vector<BYTE> MakeArchiveNoReplaceRename(const std::wstring& path)
{
    FILE_RENAME_INFO info{};
    info.FileNameLength = static_cast<DWORD>(path.size() * sizeof(WCHAR));
    constexpr auto headerBytes = offsetof(FILE_RENAME_INFO, FileName);
    std::vector<BYTE> buffer(headerBytes + info.FileNameLength + sizeof(WCHAR));
    memcpy(buffer.data(), &info, headerBytes);
    memcpy(buffer.data() + headerBytes, path.c_str(), info.FileNameLength + sizeof(WCHAR));
    return buffer;
}

inline DWORD RenameArchiveObject(HANDLE handle, std::vector<BYTE>& buffer) noexcept
{
    return SetFileInformationByHandle(handle, FileRenameInfo, buffer.data(),
                                      static_cast<DWORD>(buffer.size())) ?
        ERROR_SUCCESS : GetLastError();
}
// Persistent, human-readable intent: this is not a commit marker and is
// never authority to overwrite a pathname after the handles have gone away.
inline std::wstring ArchiveRecoveryIdentity(const BY_HANDLE_FILE_INFORMATION& info)
{
    return std::to_wstring(info.dwVolumeSerialNumber) + L":" +
        std::to_wstring(info.nFileIndexHigh) + L":" + std::to_wstring(info.nFileIndexLow);
}

// The caller retains the CREATE_NEW handle even on a write/flush failure,
// so normal cleanup can remove only the object actually created by us.
// No final name may be moved until all replacement records are flushed.
inline DWORD CreateArchiveRecoveryRecord(const std::wstring& recordPath,
    const std::wstring& target, const std::wstring& staging, const std::wstring& recovery,
    HANDLE original, HANDLE incoming, HANDLE& record)
{
    if (record != INVALID_HANDLE_VALUE)
        return ERROR_INVALID_PARAMETER;
    BY_HANDLE_FILE_INFORMATION oldInfo{}, stagedInfo{};
    if (!GetFileInformationByHandle(original, &oldInfo) ||
        !GetFileInformationByHandle(incoming, &stagedInfo))
        return GetLastError();
    const std::wstring text = L"\uFEFFOpen Salamander archive recovery record v1\r\n"
        L"Intent only; not a commit marker. Do not overwrite or delete by name alone.\r\n"
        L"Target: " + target + L"\r\nStaging: " + staging + L"\r\nOriginal recovery: " + recovery +
        L"\r\nOriginal identity (volume:index-high:index-low): " + ArchiveRecoveryIdentity(oldInfo) +
        L"\r\nStaging identity (volume:index-high:index-low): " + ArchiveRecoveryIdentity(stagedInfo) + L"\r\n";
    if (text.size() > MAXDWORD / sizeof(WCHAR))
        return ERROR_FILENAME_EXCED_RANGE;
    record = CreateFileW(recordPath.c_str(), GENERIC_WRITE | DELETE, 0, nullptr,
        CREATE_NEW, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (record == INVALID_HANDLE_VALUE)
        return GetLastError();
    DWORD written = 0;
    const DWORD bytes = static_cast<DWORD>(text.size() * sizeof(WCHAR));
    if (!WriteFile(record, text.data(), bytes, &written, nullptr))
        return GetLastError();
    if (written != bytes)
        return ERROR_WRITE_FAULT;
    return FlushFileBuffers(record) ? ERROR_SUCCESS : GetLastError();
}

inline DWORD CloseArchiveRecoveryRecord(HANDLE& record, bool preserve) noexcept
{
    if (record == INVALID_HANDLE_VALUE)
        return ERROR_SUCCESS;
    DWORD error = ERROR_SUCCESS;
    if (!preserve)
    {
        FILE_DISPOSITION_INFO remove{TRUE};
        if (!SetFileInformationByHandle(record, FileDispositionInfo, &remove, sizeof(remove)))
            error = GetLastError();
    }
    if (!CloseHandle(record) && error == ERROR_SUCCESS)
        error = GetLastError();
    record = INVALID_HANDLE_VALUE;
    return error;
}
} // namespace Salamander

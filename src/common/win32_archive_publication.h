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
} // namespace Salamander

// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "win32_long_path.h"

#include <winternl.h>
#include <climits>

namespace Salamander
{
// FILE_CREATE returns the handle to the directory we created. Separate
// CreateDirectoryW/Open calls cannot establish which object now owns the name.
inline DWORD CreateOwnedUnicodeDirectory(const std::wstring& absolute, HANDLE& handle)
{
    handle = INVALID_HANDLE_VALUE;
    std::wstring nativePath;
    DWORD error = ERROR_SUCCESS;
    if (!TryMakeExtendedLengthPath(absolute.c_str(), nativePath, error))
        return error;
    if (nativePath.size() >= USHRT_MAX / sizeof(wchar_t))
        return ERROR_FILENAME_EXCED_RANGE;
    nativePath[1] = L'?'; // Win32 extended prefix -> native DOS-device prefix.
    UNICODE_STRING name{};
    name.Buffer = nativePath.data();
    name.Length = static_cast<USHORT>(nativePath.size() * sizeof(wchar_t));
    name.MaximumLength = name.Length + sizeof(wchar_t);
    OBJECT_ATTRIBUTES object{};
    object.Length = sizeof(object);
    object.ObjectName = &name;
    object.Attributes = OBJ_CASE_INSENSITIVE;

    const HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    const auto create = reinterpret_cast<decltype(&NtCreateFile)>(GetProcAddress(ntdll, "NtCreateFile"));
    const auto winError = reinterpret_cast<decltype(&RtlNtStatusToDosError)>(
        GetProcAddress(ntdll, "RtlNtStatusToDosError"));
    if (!create || !winError)
        return ERROR_PROC_NOT_FOUND;
    HANDLE created = nullptr;
    IO_STATUS_BLOCK status{};
    const NTSTATUS result = create(&created, DELETE | FILE_READ_ATTRIBUTES | FILE_WRITE_ATTRIBUTES | SYNCHRONIZE,
        &object, &status, nullptr, FILE_ATTRIBUTE_NORMAL, FILE_SHARE_READ | FILE_SHARE_WRITE,
        FILE_CREATE, FILE_DIRECTORY_FILE | FILE_SYNCHRONOUS_IO_NONALERT, nullptr, 0);
    if (result != 0)
        return winError(result);
    handle = created;
    return ERROR_SUCCESS;
}
} // namespace Salamander

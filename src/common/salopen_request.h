// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <windows.h>
#include <limits>

namespace Salamander
{
inline constexpr DWORD SalOpenLegacyNameCapacity = MAX_PATH + 200;

struct SalOpenLegacyRequest
{
    DWORD Version;
    DWORD NameLength;
    char Name[SalOpenLegacyNameCapacity];
};
static_assert(sizeof(SalOpenLegacyRequest) == 2 * sizeof(DWORD) + SalOpenLegacyNameCapacity);

// Preserve the original bytes for the legacy IContextMenu dispatch. The
// separate --wide route still carries an exact UTF-16 name to the W shell.
inline HANDLE CreateSalOpenLegacyRequest(const char* name) noexcept
{
    if (!name)
        return nullptr;
    DWORD length = 0;
    while (length < SalOpenLegacyNameCapacity && name[length])
        ++length;
    if (length == 0 || length == SalOpenLegacyNameCapacity)
        return nullptr;

    HANDLE mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE,
                                        0, sizeof(SalOpenLegacyRequest), nullptr);
    if (!mapping)
        return nullptr;
    auto* view = static_cast<SalOpenLegacyRequest*>(MapViewOfFile(
        mapping, FILE_MAP_WRITE, 0, 0, sizeof(SalOpenLegacyRequest)));
    HANDLE readOnly = nullptr;
    if (view)
    {
        view->Version = 1;
        view->NameLength = length;
        for (DWORD i = 0; i <= length; ++i)
            view->Name[i] = name[i];
        UnmapViewOfFile(view);
        DuplicateHandle(GetCurrentProcess(), mapping, GetCurrentProcess(), &readOnly,
                        FILE_MAP_READ, TRUE, 0);
    }
    CloseHandle(mapping);
    return readOnly;
}

inline bool ReadSalOpenLegacyRequest(HANDLE mapping,
                                     char (&name)[SalOpenLegacyNameCapacity]) noexcept
{
    const auto* view = static_cast<const SalOpenLegacyRequest*>(MapViewOfFile(
        mapping, FILE_MAP_READ, 0, 0, sizeof(SalOpenLegacyRequest)));
    if (!view)
        return false;
    const DWORD length = view->NameLength;
    bool valid = view->Version == 1 && length > 0 && length < SalOpenLegacyNameCapacity;
    if (valid)
    {
        DWORD i = 0;
        for (; i < length && view->Name[i]; ++i)
            name[i] = view->Name[i];
        valid = i == length && view->Name[length] == '\0';
        name[valid ? length : 0] = '\0';
    }
    UnmapViewOfFile(view);
    return valid;
}

// The request is already read-only and inheritable. No unrelated handle is
// placed in the explicit inheritance list.
inline BOOL StartSalOpenLegacyProcess(const wchar_t* executable, wchar_t* command,
                                      HANDLE request, DWORD flags,
                                      PROCESS_INFORMATION& process) noexcept
{
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    if (size == 0)
        return FALSE;
    HANDLE heap = GetProcessHeap();
    auto* attributes = static_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(HeapAlloc(heap, 0, size));
    if (!attributes)
    {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return FALSE;
    }
    BOOL started = FALSE;
    DWORD error = ERROR_SUCCESS;
    if (InitializeProcThreadAttributeList(attributes, 1, 0, &size))
    {
        STARTUPINFOEXW startup = {};
        startup.StartupInfo.cb = sizeof(startup);
        startup.lpAttributeList = attributes;
        if (UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                      &request, sizeof(request), nullptr, nullptr))
        {
            started = CreateProcessW(executable, command, nullptr, nullptr, TRUE,
                                     flags | EXTENDED_STARTUPINFO_PRESENT, nullptr,
                                     nullptr, &startup.StartupInfo, &process);
        }
        if (!started)
            error = GetLastError();
        DeleteProcThreadAttributeList(attributes);
    }
    else
        error = GetLastError();
    HeapFree(heap, 0, attributes);
    if (!started)
        SetLastError(error);
    return started;
}

template <class UInt>
bool ParseSalOpenNumber(const wchar_t* text, UInt& value) noexcept
{
    if (!text || !*text)
        return false;
    UInt result = 0;
    for (; *text; ++text)
    {
        if (*text < L'0' || *text > L'9')
            return false;
        const auto digit = static_cast<UInt>(*text - L'0');
        if (result > ((std::numeric_limits<UInt>::max)() - digit) / 10)
            return false;
        result = result * 10 + digit;
    }
    value = result;
    return true;
}
} // namespace Salamander

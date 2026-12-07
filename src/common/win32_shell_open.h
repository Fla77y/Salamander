// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <windows.h>
#include <shellapi.h>

namespace Salamander
{
// Shared by the main program and the CRT-free SalOpen helper. The caller
// supplies the original, fully qualified UTF-16 filesystem name. Do not
// expand environment variables, manufacture aliases or retry a different
// name if the Shell does not accept this path.
inline bool InvokeWideShellDefault(HWND owner, const wchar_t* fullPath)
{
    if (!fullPath || !*fullPath)
        return false;
    const int length = lstrlenW(fullPath);
    if (length < 4 || length >= 32767)
        return false;

    const bool drive = ((fullPath[0] >= L'A' && fullPath[0] <= L'Z') ||
                        (fullPath[0] >= L'a' && fullPath[0] <= L'z')) &&
                       fullPath[1] == L':' && fullPath[2] == L'\\';
    const bool unc = fullPath[0] == L'\\' && fullPath[1] == L'\\' &&
                     fullPath[2] != L'?' && fullPath[2] != L'.' &&
                     fullPath[2] != L'\\';
    if (!drive && !unc)
        return false;

    int lastSlash = length - 1;
    while (lastSlash >= 0 && fullPath[lastSlash] != L'\\')
        --lastSlash;
    if (lastSlash < 2 || lastSlash == length - 1)
        return false;
    const int parentLength = drive && lastSlash == 2 ? 3 : lastSlash;
    HANDLE heap = GetProcessHeap();
    auto* directory = static_cast<wchar_t*>(HeapAlloc(
        heap, 0, (static_cast<SIZE_T>(parentLength) + 1) * sizeof(wchar_t)));
    auto* info = static_cast<SHELLEXECUTEINFOW*>(HeapAlloc(
        heap, HEAP_ZERO_MEMORY, sizeof(SHELLEXECUTEINFOW)));
    if (!directory || !info)
    {
        if (directory)
            HeapFree(heap, 0, directory);
        if (info)
            HeapFree(heap, 0, info);
        MessageBoxW(owner, L"Not enough memory to open the selected file.",
                    L"Open Salamander", MB_OK | MB_ICONERROR);
        return false;
    }

    for (int i = 0; i < parentLength; ++i)
        directory[i] = fullPath[i];
    directory[parentLength] = L'\0';

    info->cbSize = sizeof(SHELLEXECUTEINFOW);
    info->fMask = SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    info->hwnd = owner;
    info->lpFile = fullPath;
    info->lpDirectory = directory;
    // A null verb selects the registered default action, not necessarily
    // "open". Do not parse or reinterpret the handler's command template.
    info->nShow = SW_SHOWNORMAL;
    const BOOL launched = ShellExecuteExW(info);
    const DWORD error = launched ? ERROR_SUCCESS : GetLastError();
    HeapFree(heap, 0, info);
    HeapFree(heap, 0, directory);
    if (!launched && error != ERROR_CANCELLED)
    {
        wchar_t message[512];
        if (!FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                            nullptr, error, 0, message, 512, nullptr))
            lstrcpyW(message, L"Windows could not open the selected file.");
        MessageBoxW(owner, message, L"Open Salamander", MB_OK | MB_ICONERROR);
    }
    return launched != FALSE;
}
} // namespace Salamander

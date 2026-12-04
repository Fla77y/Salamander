// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "../../src/common/delete_manager_notification.h"

#include <cstdio>

#pragma comment(lib, "user32.lib")

namespace
{
constexpr UINT notification = WM_APP + 3;

bool Notify_WhenPostFails_RetriesOnTheNextRequest()
{
    BOOL pending = FALSE;
    unsigned attempts = 0;
    const auto notify = [&]() -> DWORD {
        return ++attempts == 1 ? ERROR_NOT_ENOUGH_QUOTA : ERROR_SUCCESS;
    };

    const DWORD first = Salamander::NotifyDeleteManagerIfIdle(pending, notify);
    const bool retryAllowed = !pending;
    const DWORD second = Salamander::NotifyDeleteManagerIfIdle(pending, notify);
    const DWORD third = Salamander::NotifyDeleteManagerIfIdle(pending, notify);

    return first == ERROR_NOT_ENOUGH_QUOTA && retryAllowed &&
           second == ERROR_SUCCESS && third == ERROR_SUCCESS &&
           attempts == 2 && pending;
}

bool Notify_WhenWindowBecomesAvailable_PostsOnceUntilDrained()
{
    HWND window = nullptr;
    BOOL pending = FALSE;
    const auto notify = [&]() -> DWORD {
        if (!window)
            return ERROR_INVALID_WINDOW_HANDLE;
        return PostMessageW(window, notification, 0, 0) ? ERROR_SUCCESS : GetLastError();
    };

    const DWORD absent = Salamander::NotifyDeleteManagerIfIdle(pending, notify);
    if (absent != ERROR_INVALID_WINDOW_HANDLE || pending)
        return false;

    window = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE,
                            nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!window)
        return false;

    const DWORD first = Salamander::NotifyDeleteManagerIfIdle(pending, notify);
    const DWORD duplicate = Salamander::NotifyDeleteManagerIfIdle(pending, notify);
    MSG message{};
    const bool received = PeekMessageW(&message, window, notification, notification, PM_REMOVE) != FALSE;
    const bool repeated = PeekMessageW(&message, window, notification, notification, PM_REMOVE) != FALSE;
    pending = FALSE; // The consumer has drained the previous notification.
    const DWORD next = Salamander::NotifyDeleteManagerIfIdle(pending, notify);
    const bool receivedNext = PeekMessageW(&message, window, notification, notification, PM_REMOVE) != FALSE;
    const bool destroyed = DestroyWindow(window) != FALSE;

    return first == ERROR_SUCCESS && duplicate == ERROR_SUCCESS && received && !repeated &&
           next == ERROR_SUCCESS && receivedNext && pending && destroyed;
}
}

int main()
{
    if (!Notify_WhenPostFails_RetriesOnTheNextRequest())
    {
        std::fputs("FAIL: a failed notification blocked the next cleanup request\n", stderr);
        return 1;
    }
    if (!Notify_WhenWindowBecomesAvailable_PostsOnceUntilDrained())
    {
        std::fputs("FAIL: notification was lost or duplicated at the message-only window\n", stderr);
        return 2;
    }
    std::puts("PASS: failed or unavailable posts leave the cleanup queue eligible for notification");
    return 0;
}

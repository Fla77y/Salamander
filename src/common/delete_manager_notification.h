// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <windows.h>

namespace Salamander
{
// Called with the queue lock held. The notifier returns a Win32 error code
// and is only consulted when no notification or drain is already pending.
template <class Notify>
DWORD NotifyDeleteManagerIfIdle(BOOL& pending, Notify notify)
{
    if (pending)
        return ERROR_SUCCESS;

    const DWORD error = notify();
    if (error == ERROR_SUCCESS)
        pending = TRUE;
    return error;
}
} // namespace Salamander

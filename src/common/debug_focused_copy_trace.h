// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#ifdef _DEBUG
#include <windows.h>
#include <cstdio>

namespace Salamander
{
// Opt-in, scoped to CM_CLIPCOPYNAME/CM_CLIPCOPYFULLNAME on the GUI thread.
// No clipboard contents, file names, or paths are written. No clipboard
// acquisition or modification is performed by the observer.
inline thread_local bool FocusedCopyTraceActive = false;

class ScopedFocusedCopyTrace
{
    bool Previous;
public:
    explicit ScopedFocusedCopyTrace(bool enabled = true) : Previous(FocusedCopyTraceActive)
    {
        if (!enabled)
        {
            FocusedCopyTraceActive = false;
            return;
        }
        const DWORD saved = GetLastError();
        wchar_t file[MAX_PATH];
        const DWORD length = GetEnvironmentVariableW(
            L"OPENSAL_FOCUSED_COPY_TRACE_FILE", file, _countof(file));
        FocusedCopyTraceActive = length != 0 && length < _countof(file);
        SetLastError(saved);
    }
    ~ScopedFocusedCopyTrace() { FocusedCopyTraceActive = Previous; }
    ScopedFocusedCopyTrace(const ScopedFocusedCopyTrace&) = delete;
    ScopedFocusedCopyTrace& operator=(const ScopedFocusedCopyTrace&) = delete;
};

inline void TraceFocusedCopy(const char* stage, HWND requestedOwner, DWORD a, DWORD b)
{
    if (!FocusedCopyTraceActive)
        return;

    const DWORD saved = GetLastError();
    const DWORD sequence = GetClipboardSequenceNumber();
    const HWND owner = GetClipboardOwner();
    const HWND opener = GetOpenClipboardWindow();
    DWORD ownerPid = 0, openerPid = 0;
    if (owner)
        GetWindowThreadProcessId(owner, &ownerPid);
    if (opener)
        GetWindowThreadProcessId(opener, &openerPid);

    wchar_t file[MAX_PATH];
    const DWORD length = GetEnvironmentVariableW(
        L"OPENSAL_FOCUSED_COPY_TRACE_FILE", file, _countof(file));
    if (length != 0 && length < _countof(file))
    {
        HANDLE log = CreateFileW(file, FILE_APPEND_DATA,
                                 FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                 OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (log != INVALID_HANDLE_VALUE)
        {
            char line[512];
            const int count = _snprintf_s(line, _countof(line), _TRUNCATE,
                "tick=%llu pid=%lu tid=%lu stage=%s seq=%lu requested=%p owner=%p ownerPid=%lu opener=%p openerPid=%lu a=%lu b=%lu\r\n",
                static_cast<unsigned long long>(GetTickCount64()),
                GetCurrentProcessId(), GetCurrentThreadId(), stage, sequence,
                static_cast<void*>(requestedOwner), static_cast<void*>(owner), ownerPid,
                static_cast<void*>(opener), openerPid, a, b);
            DWORD written = 0;
            if (count > 0)
                WriteFile(log, line, static_cast<DWORD>(count), &written, nullptr);
            CloseHandle(log);
        }
    }
    SetLastError(saved);
}
} // namespace Salamander
#define OPENSAL_FOCUSED_COPY_TRACE(stage, owner, a, b) Salamander::TraceFocusedCopy(stage, owner, a, b)
#else
#define OPENSAL_FOCUSED_COPY_TRACE(stage, owner, a, b) ((void)0)
#endif

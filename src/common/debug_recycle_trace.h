// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#ifdef _DEBUG
#include <windows.h>
#include <cstdio>
#include <cstddef>

namespace Salamander
{
// Opt-in local diagnostic. Never records file names, paths or clipboard data.
// The caller supplies an absolute log filename via OPENSAL_RECYCLE_TRACE_FILE.
// Keep the original Win32 error and never turn a logging failure into a
// product failure. No file I/O or stack capture exists in Release builds.
inline void TraceRecyclePanel(const char* stage, HWND panel,
                              std::size_t ansiLength, std::size_t wideLength,
                              DWORD a, DWORD b, bool captureStack = false)
{
    const DWORD savedError = GetLastError();
    wchar_t file[MAX_PATH];
    const DWORD length = GetEnvironmentVariableW(L"OPENSAL_RECYCLE_TRACE_FILE",
                                                  file, _countof(file));
    if (length != 0 && length < _countof(file))
    {
        HANDLE log = CreateFileW(file, FILE_APPEND_DATA,
                                 FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                 OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (log != INVALID_HANDLE_VALUE)
        {
            char line[512];
            const int count = _snprintf_s(
                line, _countof(line), _TRUNCATE,
                "tick=%llu pid=%lu tid=%lu panel=%p %s ansi=%zu wide=%zu a=0x%08lX b=0x%08lX\r\n",
                static_cast<unsigned long long>(GetTickCount64()),
                GetCurrentProcessId(), GetCurrentThreadId(),
                static_cast<void*>(panel), stage, ansiLength, wideLength, a, b);
            DWORD written = 0;
            if (count > 0)
                WriteFile(log, line, static_cast<DWORD>(count), &written, nullptr);
            if (captureStack)
            {
                void* frames[16] = {};
                const USHORT captured = CaptureStackBackTrace(0, _countof(frames), frames, nullptr);
                for (USHORT i = 0; i < captured; ++i)
                {
                    MEMORY_BASIC_INFORMATION info = {};
                    const bool identified = VirtualQuery(frames[i], &info, sizeof(info)) != 0;
                    const int frameCount = _snprintf_s(
                        line, _countof(line), _TRUNCATE,
                        "pid=%lu tid=%lu panel=%p rescue-stack frame=%u address=%p base=%p\r\n",
                        GetCurrentProcessId(), GetCurrentThreadId(),
                        static_cast<void*>(panel), static_cast<unsigned int>(i),
                        frames[i], identified ? info.AllocationBase : nullptr);
                    if (frameCount > 0)
                        WriteFile(log, line, static_cast<DWORD>(frameCount), &written, nullptr);
                }
            }
            CloseHandle(log);
        }
    }
    SetLastError(savedError);
}
} // namespace Salamander
#endif

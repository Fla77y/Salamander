// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
// CommentsTranslationProject: TRANSLATED

#include <windows.h>

#include "lstrfix.h"

#pragma warning(3 : 4706) // warning C4706: assignment within conditional expression

/*
SALSPAWN errorcodes:
  err -> External prg err
  retBase -> bad options
  retBase + 1 -> no executable
  retBase * 2 + err -> CreateProcess err
  retBase * 3 + err -> WaitForSingleObject err
  retBase * 4 + err -> GetExitCode err
*/

BOOL CtrlHandler(DWORD fdwCtrlType)
{
    switch (fdwCtrlType)
    {
    // Ignore CTRL+C, Ctrl+Break, and other valid termination reasons, because the
    // launched external archiver must terminate first. Otherwise it keeps running
    // even after Salamander reports that compression or decompression has finished.
    case CTRL_C_EVENT:
    case CTRL_BREAK_EVENT:
    case CTRL_CLOSE_EVENT:
    case CTRL_LOGOFF_EVENT:
    case CTRL_SHUTDOWN_EVENT:
        return TRUE;

    default:
        return FALSE;
    }
}

// ****************************************************************************
// EnableExceptionsOn64
//

// We want to receive SEH exceptions even on x64 Windows 7 SP1 and later.
// http://blog.paulbetts.org/index.php/2010/07/20/the-case-of-the-disappearing-onload-exception-user-mode-callback-exceptions-in-x64/
// http://connect.microsoft.com/VisualStudio/feedback/details/550944/hardware-exceptions-on-x64-machines-are-silently-caught-in-wndproc-messages
// http://support.microsoft.com/kb/976038
void EnableExceptionsOn64()
{
    typedef BOOL(WINAPI * FSetProcessUserModeExceptionPolicy)(DWORD dwFlags);
    typedef BOOL(WINAPI * FGetProcessUserModeExceptionPolicy)(LPDWORD dwFlags);
    typedef BOOL(WINAPI * FIsWow64Process)(HANDLE, PBOOL);
#define PROCESS_CALLBACK_FILTER_ENABLED 0x1

    HINSTANCE hDLL = LoadLibrary("KERNEL32.DLL");
    if (hDLL != NULL)
    {
        FIsWow64Process isWow64 = (FIsWow64Process)GetProcAddress(hDLL, "IsWow64Process");                                                      // Min: XP SP2
        FSetProcessUserModeExceptionPolicy set = (FSetProcessUserModeExceptionPolicy)GetProcAddress(hDLL, "SetProcessUserModeExceptionPolicy"); // Min: Vista with hotfix
        FGetProcessUserModeExceptionPolicy get = (FGetProcessUserModeExceptionPolicy)GetProcAddress(hDLL, "GetProcessUserModeExceptionPolicy"); // Min: Vista with hotfix
        if (isWow64 != NULL && set != NULL && get != NULL)
        {
            BOOL bIsWow64;
            if (isWow64(GetCurrentProcess(), &bIsWow64) && bIsWow64)
            {
                DWORD dwFlags;
                if (get(&dwFlags))
                    set(dwFlags & ~PROCESS_CALLBACK_FILTER_ENABLED);
            }
        }
        FreeLibrary(hDLL);
    }
}

void mainCRTStartup()
{
    EnableExceptionsOn64();
    SetConsoleCtrlHandler((PHANDLER_ROUTINE)CtrlHandler, TRUE);
    BOOL help = FALSE;
    BOOL error = FALSE;
    DWORD retBase = 10000;
    DWORD exitCode;

    // Do not show critical errors such as "no disk in drive A:".
    SetErrorMode(SetErrorMode(0) | SEM_FAILCRITICALERRORS);

    const wchar_t* cmdline = GetCommandLineW();
    // skip leading spaces
    while (*cmdline == L' ' || *cmdline == L'\t')
        cmdline++;
    // skip exe name
    if (*cmdline == L'"')
    {
        cmdline++;
        while (*cmdline != L'\0' && *cmdline != L'"')
            cmdline++;
        if (*cmdline == L'"')
            cmdline++;
    }
    else
        while (*cmdline != L'\0' && *cmdline != L' ' && *cmdline != L'\t')
            cmdline++;
    // Parse only SalSpawn's switches. Windows and the archiver interpret
    // the remaining command line, including its original quoting.
    for (;;)
    {
        while (*cmdline == L' ' || *cmdline == L'\t')
            cmdline++;
        if (*cmdline != L'-' && *cmdline != L'/')
            break;

        switch (*++cmdline)
        {
        case L'?':
        case L'h':
        case L'H':
            help = TRUE;
            cmdline++;
            break;
        case L'c':
            cmdline++;
            if (*cmdline < L'0' || *cmdline > L'9')
            {
                help = TRUE;
                break;
            }
            retBase = 0;
            while (*cmdline >= L'0' && *cmdline <= L'9')
            {
                const DWORD digit = *cmdline++ - L'0';
                // Keep all four Windows-error ranges representable.
                if (retBase > (MAXDWORD / 5 - digit) / 10)
                    ExitProcess(10000);
                retBase = retBase * 10 + digit;
            }
            if (*cmdline != L' ' && *cmdline != L'\t' && *cmdline != L'\0')
                help = TRUE;
            break;
        default:
            ExitProcess(retBase);
        }
    }

    if (*cmdline == L'\0' || help)
    {
        static const char helpText[] =
            "SALSPAWN: Spawn for Open Salamander, Copyright (C) 1998-2023 Open Salamander Authors\n\n"
            "Usage: salspawn [-|/<switch>] <executable> [exe params]\n\n"
            "Available switches:\n"
            "  ?,h,H - this help screen\n"
            "  c<num> - sets base of SALSPAWN error level to <num>\n\n";
        DWORD written;
        WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), helpText,
                  static_cast<DWORD>(sizeof(helpText) - 1), &written, NULL);
        ExitProcess(retBase + 1);
    }

    // CreateProcessW requires a writable buffer and counts the terminator
    // in its 32767-unit limit. SalSpawn is linked without a C runtime.
    const int length = lstrlenW(cmdline);
    if (length >= 32767)
        ExitProcess(ERROR_FILENAME_EXCED_RANGE + retBase * 2);
    HANDLE heap = GetProcessHeap();
    auto* archiverCommand = static_cast<wchar_t*>(HeapAlloc(heap, 0, (length + 1) * sizeof(wchar_t)));
    if (archiverCommand == NULL)
        ExitProcess(ERROR_NOT_ENOUGH_MEMORY + retBase * 2);
    lstrcpyW(archiverCommand, cmdline);

    PROCESS_INFORMATION pi;
    STARTUPINFOW si;
    si.cb = sizeof(si);
    si.lpReserved = NULL;
    si.lpTitle = NULL;
    si.lpDesktop = NULL;
    si.cbReserved2 = 0;
    si.lpReserved2 = 0;
    si.dwFlags = 0;
    const BOOL created = CreateProcessW(NULL, archiverCommand, NULL, NULL, TRUE, CREATE_NEW_PROCESS_GROUP,
                                        NULL, NULL, &si, &pi);
    const DWORD createError = created ? ERROR_SUCCESS : GetLastError();
    HeapFree(heap, 0, archiverCommand);
    if (!created)
        ExitProcess(createError + retBase * 2);

    if (WaitForSingleObject(pi.hProcess, INFINITE) == WAIT_FAILED)
    {
        exitCode = GetLastError() + retBase * 3;
        goto EXIT1;
    }

    if (!GetExitCodeProcess(pi.hProcess, &exitCode))
    {
        exitCode = GetLastError() + retBase * 4;
    }
EXIT1:
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    ExitProcess(exitCode);
}

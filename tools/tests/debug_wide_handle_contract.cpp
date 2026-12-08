// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

// Compile the actual debug tracking interface even in the standalone
// native test build, which normally has monitoring disabled.
#include <windows.h>
#include <tchar.h>
#include <commctrl.h>
#include <oleidl.h>
#include <type_traits>
#include <cstdio>

#define HANDLES_ENABLE
#include "../../src/common/handles.h"

#ifdef UNICODE
#error This regression must exercise the ANSI host with explicit W APIs.
#endif

// The monitored W calls must compile with the real UTF-16 Win32 signatures.
// Unevaluated expressions deliberately do not create registry keys or
// processes; the actual tracker implementation is linked by the core build.
static_assert(std::is_same_v<decltype(HANDLES_Q(RegOpenKeyExW(
    HKEY_CURRENT_USER, L"Unicode", 0, KEY_READ, static_cast<PHKEY>(nullptr)))), LSTATUS>);
static_assert(std::is_same_v<decltype(HANDLES(CreateProcessW(
    L"probe.exe", static_cast<LPWSTR>(nullptr), nullptr, nullptr,
    FALSE, 0, nullptr, L"C:\\", static_cast<LPSTARTUPINFOW>(nullptr),
    static_cast<LPPROCESS_INFORMATION>(nullptr)))), BOOL>);

// Existing ANSI and closing contracts must remain available.
static_assert(std::is_same_v<decltype(HANDLES_Q(RegOpenKeyEx(
    HKEY_CURRENT_USER, "legacy", 0, KEY_READ, static_cast<PHKEY>(nullptr)))), LSTATUS>);
static_assert(std::is_same_v<decltype(HANDLES(CreateProcess(
    "probe.exe", static_cast<LPSTR>(nullptr), nullptr, nullptr,
    FALSE, 0, nullptr, "C:\\", static_cast<LPSTARTUPINFOA>(nullptr),
    static_cast<LPPROCESS_INFORMATION>(nullptr)))), BOOL>);
static_assert(std::is_same_v<decltype(HANDLES(RegCloseKey(
    static_cast<HKEY>(nullptr)))), LSTATUS>);
static_assert(std::is_same_v<decltype(HANDLES(CloseHandle(
    static_cast<HANDLE>(nullptr)))), BOOL>);

int main()
{
    std::puts("PASS: ANSI debug host accepts monitored W and legacy API signatures.");
    return 0;
}

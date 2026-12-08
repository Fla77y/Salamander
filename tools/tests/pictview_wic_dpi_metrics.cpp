// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

// Match pictview.props, not the SDK's default target version.
#define WINVER 0x0601
#define _WIN32_WINNT 0x0601
#include "../../src/plugins/pictview/WicDpiMetrics.h"
#include <cstdio>

namespace
{
using namespace pictview::wic;
HWND expectedWindow = nullptr;
UINT returnedDpi = 144;
int dpiCalls = 0, modernCalls = 0, legacyCalls = 0;
bool argumentsCorrect = true;

UINT WINAPI WindowDpi(HWND window)
{
    ++dpiCalls;
    argumentsCorrect = argumentsCorrect && window == expectedWindow;
    return returnedDpi;
}

int WINAPI ModernMetric(int index, UINT dpi)
{
    ++modernCalls;
    argumentsCorrect = argumentsCorrect && dpi == returnedDpi &&
        index == (modernCalls == 1 ? SM_CXVSCROLL : SM_CYHSCROLL);
    return index == SM_CXVSCROLL ? 31 : 37;
}

int WINAPI LegacyMetric(int index)
{
    ++legacyCalls;
    argumentsCorrect = argumentsCorrect &&
        index == (legacyCalls == 1 ? SM_CXVSCROLL : SM_CYHSCROLL);
    return index == SM_CXVSCROLL ? 17 : 19;
}

bool Check(const char* label, DpiMetricsApi api, UINT dpi, bool useModern, int expectedDpiCalls)
{
    returnedDpi = dpi;
    dpiCalls = modernCalls = legacyCalls = 0;
    argumentsCorrect = true;
    const auto value = GetScrollbarMetrics(expectedWindow, api, LegacyMetric);
    const bool ok = argumentsCorrect && dpiCalls == expectedDpiCalls &&
        modernCalls == (useModern ? 2 : 0) && legacyCalls == (useModern ? 0 : 2) &&
        value.width == (useModern ? 31 : 17) && value.height == (useModern ? 37 : 19);
    if (!ok) std::fprintf(stderr, "FAIL: %s\n", label);
    return ok;
}
}

int main()
{
    using namespace pictview::wic;
    // No window creation or desktop interaction; the mock sees the exact HWND.
    expectedWindow = reinterpret_cast<HWND>(static_cast<UINT_PTR>(1));
    bool ok = Check("modern per-window DPI", {WindowDpi, ModernMetric}, 144, true, 1);
    ok = Check("96 DPI still uses the modern metric", {WindowDpi, ModernMetric}, 96, true, 1) && ok;
    ok = Check("invalid window DPI", {WindowDpi, ModernMetric}, 0, false, 1) && ok;
    ok = Check("no window DPI export", {nullptr, ModernMetric}, 144, false, 0) && ok;
    ok = Check("no per-DPI metric export", {WindowDpi, nullptr}, 144, false, 0) && ok;
    ok = Check("neither export available", {}, 144, false, 0) && ok;
    const HMODULE user32 = GetModuleHandleW(L"user32.dll");
    const auto api = ResolveDpiMetricsApi();
    if (!user32 ||
        (api.windowDpi != nullptr) != (GetProcAddress(user32, "GetDpiForWindow") != nullptr) ||
        (api.metricForDpi != nullptr) != (GetProcAddress(user32, "GetSystemMetricsForDpi") != nullptr))
    {
        std::fputs("FAIL: actual USER32 export resolution\n", stderr);
        ok = false;
    }
    const auto fallback = GetScrollbarMetrics(nullptr);
    if (fallback.width != GetSystemMetrics(SM_CXVSCROLL) ||
        fallback.height != GetSystemMetrics(SM_CYHSCROLL))
    {
        std::fputs("FAIL: actual invalid-HWND fallback\n", stderr);
        ok = false;
    }
    if (ok) std::puts("PASS: optional DPI metrics and system fallback at the plugin SDK target.");
    return ok ? 0 : 1;
}

// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <windows.h>
#include <cstring>

namespace pictview::wic
{
// Keep the plugin's existing Windows SDK target. These two USER32 exports
// are optional on older systems and must not become static imports.
struct DpiMetricsApi
{
    using WindowDpi = UINT (WINAPI*)(HWND);
    using MetricForDpi = int (WINAPI*)(int, UINT);
    using LegacyMetric = int (WINAPI*)(int);

    WindowDpi windowDpi = nullptr;
    MetricForDpi metricForDpi = nullptr;
};

struct ScrollbarMetrics
{
    int width;
    int height;
};

template<class Function>
inline Function LoadDpiExport(HMODULE module, const char* name) noexcept
{
    const FARPROC address = module ? GetProcAddress(module, name) : nullptr;
    Function function = nullptr;
    // Windows function pointers have the same representation. Copying the
    // pointer avoids an incompatible-function-pointer cast warning under /W4.
    static_assert(sizeof(function) == sizeof(address));
    std::memcpy(&function, &address, sizeof(function));
    return function;
}

inline DpiMetricsApi ResolveDpiMetricsApi() noexcept
{
    const HMODULE user32 = GetModuleHandleW(L"user32.dll");
    return {
        LoadDpiExport<DpiMetricsApi::WindowDpi>(user32, "GetDpiForWindow"),
        LoadDpiExport<DpiMetricsApi::MetricForDpi>(user32, "GetSystemMetricsForDpi")
    };
}

inline ScrollbarMetrics GetScrollbarMetrics(HWND window, const DpiMetricsApi& api,
    DpiMetricsApi::LegacyMetric legacy = ::GetSystemMetrics) noexcept
{
    if (api.windowDpi && api.metricForDpi)
    {
        const UINT dpi = api.windowDpi(window);
        if (dpi)
            return {api.metricForDpi(SM_CXVSCROLL, dpi),
                    api.metricForDpi(SM_CYHSCROLL, dpi)};
    }
    return {legacy(SM_CXVSCROLL), legacy(SM_CYHSCROLL)};
}

inline ScrollbarMetrics GetScrollbarMetrics(HWND window) noexcept
{
    static const DpiMetricsApi api = ResolveDpiMetricsApi();
    return GetScrollbarMetrics(window, api);
}
}

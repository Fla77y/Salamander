// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
// Opt-in local desktop smoke. Exercises the real native viewer HWND, not the
// Salamander plug-in manager or its legacy process-wide SDK registration.

#include "../../src/plugins/pictview/WicNativeViewer.h"

#include <windows.h>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

namespace
{
std::atomic<HWND> opened{nullptr};
std::atomic<int> closed{0};
constexpr UINT kTestColorChange = WM_APP + 51;
std::atomic<bool> changedAppearance{false};

pictview::wic::NativeViewerColors ReadTestColors() noexcept
{
    return {changedAppearance.load() ? RGB(50, 60, 70) : RGB(10, 20, 30),
            RGB(80, 90, 100), RGB(110, 120, 130), RGB(140, 150, 160)};
}

void OnOpen(HWND window)
{
    opened.store(window);
}

void OnClose(HWND window)
{
    if (window == opened.load())
        ++closed;
}

bool CreateBmpFixture(std::string& path, bool asymmetricResolution = false)
{
    char temp[MAX_PATH + 1] = {};
    if (!GetTempPathA(MAX_PATH + 1, temp))
        return false;
    char temporary[MAX_PATH + 1] = {};
    if (!GetTempFileNameA(temp, "pwi", 0, temporary))
        return false;
    DeleteFileA(temporary);
    path = std::string(temporary) + ".bmp";

    std::array<unsigned char, 62> data = {
    0x42, 0x4D, 62, 0, 0, 0, 0, 0, 0, 0, 54, 0, 0, 0, // BITMAPFILEHEADER
    40, 0, 0, 0, 2, 0, 0, 0, 1, 0, 0, 0, 1, 0, 24, 0, // BITMAPINFOHEADER
    0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 255, 0, 255, 0, 0, 0 // red and green BGR; 2-byte row padding
};
    if (asymmetricResolution)
    {
        // Independent BMP header values, in pixels per metre: 300 x 150 DPI.
        data[38] = 0x23;
        data[39] = 0x2E;
        data[42] = 0x12;
        data[43] = 0x17;
    }
    HANDLE file = CreateFileA(path.c_str(), GENERIC_WRITE, 0, nullptr,
                              CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    DWORD written = 0;
    const bool ok = WriteFile(file, data.data(), static_cast<DWORD>(data.size()),
                              &written, nullptr) && written == data.size();
    CloseHandle(file);
    return ok;
}
// Two full-size 1x1 GIF frames, red for 300 ms and green for 500 ms.
// The independent palette indices and delay bytes are embedded in the fixture.
constexpr std::array<unsigned char, 107> kPlaybackGif = {
    0x47, 0x49, 0x46, 0x38, 0x39, 0x61, 0x01, 0x00, 0x01, 0x00, 0x81, 0x00,
    0x00, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x21, 0xFF, 0x0B, 0x4E, 0x45, 0x54, 0x53, 0x43, 0x41, 0x50, 0x45,
    0x32, 0x2E, 0x30, 0x03, 0x01, 0x00, 0x00, 0x00, 0x21, 0xF9, 0x04, 0x08,
    0x1E, 0x00, 0x00, 0x00, 0x2C, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01,
    0x00, 0x00, 0x08, 0x04, 0x00, 0x01, 0x04, 0x04, 0x00, 0x21, 0xF9, 0x04,
    0x08, 0x32, 0x00, 0x00, 0x00, 0x2C, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00,
    0x01, 0x00, 0x81, 0x00, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x08, 0x04, 0x00, 0x01, 0x04, 0x04, 0x00, 0x3B,
};

bool CreateGifFixture(std::wstring& path)
{
    wchar_t temp[MAX_PATH + 1]{}, fileName[MAX_PATH + 1]{};
    const DWORD length = GetTempPathW(MAX_PATH + 1, temp);
    if (!length || length > MAX_PATH || !GetTempFileNameW(temp, L"pwg", 0, fileName))
        return false;
    path = fileName;
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                              TRUNCATE_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
    {
        DeleteFileW(path.c_str());
        return false;
    }
    DWORD written = 0;
    const bool ok = WriteFile(file, kPlaybackGif.data(), static_cast<DWORD>(kPlaybackGif.size()),
                              &written, nullptr) && written == kPlaybackGif.size();
    CloseHandle(file);
    if (!ok)
        DeleteFileW(path.c_str());
    return ok;
}

// Render through the actual viewer's WM_PRINTCLIENT path. The destination
// belongs to this test process; no other desktop window is sampled.
bool ReadViewerPixel(HWND hwnd, HDC dc, COLORREF& pixel)
{
    RECT rect{};
    if (!GetClientRect(hwnd, &rect) || rect.right <= 0 || rect.bottom <= 0 ||
        rect.right > 1024 || rect.bottom > 1024)
        return false;
    DWORD_PTR result = 0;
    if (!SendMessageTimeoutW(hwnd, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(dc),
                             PRF_CLIENT, SMTO_BLOCK | SMTO_ABORTIFHUNG, 1000, &result))
        return false;
    // The logical GIF canvas is 1 x 1. Center its extent before rounding.
    pixel = GetPixel(dc, (rect.right - 1) / 2, (rect.bottom - 1) / 2);
    return pixel != CLR_INVALID;
}

bool WaitForViewerColor(HWND hwnd, HDC dc, COLORREF expected)
{
    const ULONGLONG deadline = GetTickCount64() + 4000;
    do
    {
        COLORREF actual = CLR_INVALID;
        if (!ReadViewerPixel(hwnd, dc, actual))
            return false;
        if (actual == expected)
            return true;
        Sleep(20);
    } while (GetTickCount64() < deadline);
    return false;
}

bool ReadViewerCorner(HWND hwnd, HDC dc, COLORREF expected)
{
    DWORD_PTR result = 0;
    if (!SendMessageTimeoutW(hwnd, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(dc),
                             PRF_CLIENT, SMTO_BLOCK | SMTO_ABORTIFHUNG, 1000, &result))
        return false;
    return GetPixel(dc, 0, 0) == expected;
}

bool ExpectUnscaledFullscreenGif(HWND hwnd, HDC dc, COLORREF workspace)
{
    RECT client{};
    if (!GetClientRect(hwnd, &client) || client.right < 4 || client.bottom < 4)
        return false;
    const LONG centerX = (client.right - 1) / 2;
    const LONG centerY = (client.bottom - 1) / 2;
    // Capture a patch around the image even on monitors wider than the bitmap.
    POINT origin{};
    if (!SetViewportOrgEx(dc, 1 - centerX, 1 - centerY, &origin))
        return false;
    DWORD_PTR result = 0;
    if (!SendMessageTimeoutW(hwnd, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(dc),
            PRF_CLIENT, SMTO_BLOCK | SMTO_ABORTIFHUNG, 1000, &result))
        return false; // The viewer may still own the DC until thread shutdown.
    if (!SetViewportOrgEx(dc, origin.x, origin.y, nullptr))
        return false;
    return GetPixel(dc, 1, 1) == RGB(255, 0, 0) &&
           GetPixel(dc, 0, 1) == workspace && GetPixel(dc, 2, 1) == workspace &&
           GetPixel(dc, 1, 0) == workspace && GetPixel(dc, 1, 2) == workspace;
}

bool ExpectPaintedExtent(HWND window, HDC dc, LONG width, LONG height)
{
    RECT client{};
    DWORD_PTR result = 0;
    if (!GetClientRect(window, &client) || client.right < 10 || client.bottom < 10 ||
        client.right > 1024 || client.bottom > 1024 ||
        !SendMessageTimeoutW(window, WM_PRINTCLIENT, reinterpret_cast<WPARAM>(dc),
            PRF_CLIENT, SMTO_BLOCK | SMTO_ABORTIFHUNG, 1000, &result))
        return false;
    const LONG left = (client.right - width) / 2;
    const LONG top = (client.bottom - height) / 2;
    for (LONG y = top - 2; y < top + height + 2; ++y)
        for (LONG x = left - 2; x < left + width + 2; ++x)
        {
            const COLORREF pixel = GetPixel(dc, x, y);
            const bool inside = x >= left && x < left + width && y >= top && y < top + height;
            if (pixel == CLR_INVALID || inside == (pixel == RGB(10, 20, 30)))
                return false;
        }
    return true;
}

pictview::wic::NativeViewerInputPolicy AspectTestPolicy() noexcept
{
    using Command = pictview::wic::NativeViewerCommand;
    pictview::wic::NativeViewerInputPolicy policy{};
    policy.mapCommand = [](UINT id) noexcept {
        if (id == 1001) return Command::Fit;
        if (id == 1002) return Command::RotateRight;
        if (id == 1003) return Command::Width;
        if (id == 1004) return Command::ZoomMax;
        return Command::None;
    };
    return policy;
}

bool TestImageDisplayResolution(bool asymmetric)
{
    std::string path;
    if (!CreateBmpFixture(path, asymmetric))
        return false;
    HANDLE ready = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!ready)
    {
        DeleteFileA(path.c_str());
        return false;
    }
    opened.store(nullptr);
    closed.store(0);
    changedAppearance.store(false);
    BOOL created = FALSE;
    unsigned viewerResult = UINT_MAX;
    std::thread viewer([&] {
        viewerResult = pictview::wic::RunNativeViewer(path.c_str(), GetModuleHandleW(nullptr),
            CW_USEDEFAULT, CW_USEDEFAULT, 640, 480, SW_SHOWNOACTIVATE, FALSE,
            FALSE, nullptr, nullptr, ready, &created, OnOpen, OnClose, false,
            ReadTestColors, kTestColorChange, pictview::wic::NativeViewerZoom::Original,
            {}, AspectTestPolicy);
    });
    const bool started = WaitForSingleObject(ready, 15000) == WAIT_OBJECT_0 && created;
    const HWND window = opened.load();
    HDC screen = GetDC(nullptr);
    HDC dc = screen ? CreateCompatibleDC(screen) : nullptr;
    HBITMAP bitmap = dc ? CreateCompatibleBitmap(screen, 1024, 1024) : nullptr;
    HGDIOBJ original = bitmap ? SelectObject(dc, bitmap) : nullptr;
    if (screen)
        ReleaseDC(nullptr, screen);

    DWORD_PTR result = 0;
    bool ok = started && window && IsWindow(window) && original && original != HGDI_ERROR;
    if (ok)
    {
        constexpr UINT sendFlags = SMTO_BLOCK | SMTO_ABORTIFHUNG;
        const auto command = [&](WPARAM id) {
            return SendMessageTimeoutW(window, WM_COMMAND, id, 0, sendFlags, 1000, &result) != 0;
        };
        // The 2 x 1 raster is displayed as 2 x 2 only with non-square pixels.
        const LONG originalHeight = asymmetric ? 2 : 1;
        const bool originalSize = ExpectPaintedExtent(window, dc, 2, originalHeight);
        const bool width = command(1003) && ExpectPaintedExtent(window, dc, 2, originalHeight);
        const bool zoom = command(1004) && ExpectPaintedExtent(window, dc, 32, originalHeight * 16);
        const bool fit = command(1001) && ExpectPaintedExtent(window, dc, 2, originalHeight);
        // After rotation the axes swap, so the 1 x 2 raster contracts instead.
        const bool rotated = command(1002) &&
                             ExpectPaintedExtent(window, dc, 1, asymmetric ? 1 : 2);
        ok = originalSize && width && zoom && fit && rotated;
    }
    if (window && IsWindow(window))
        PostMessageW(window, WM_CLOSE, 0, 0);
    if (WaitForSingleObject(viewer.native_handle(), 15000) != WAIT_OBJECT_0)
    {
        std::fputs("FAIL: aspect-ratio viewer thread did not terminate\n", stderr);
        std::exit(1);
    }
    viewer.join();
    if (original && original != HGDI_ERROR)
        SelectObject(dc, original);
    if (bitmap)
        DeleteObject(bitmap);
    if (dc)
        DeleteDC(dc);
    CloseHandle(ready);
    const bool removed = DeleteFileA(path.c_str()) != FALSE;
    return ok && viewerResult == 0 && closed.load() == 1 && removed;
}

bool TestViewerAppearance(HWND hwnd, HDC dc)
{
    RECT normal{};
    MONITORINFO monitor{};
    monitor.cbSize = sizeof(monitor);
    if (!GetWindowRect(hwnd, &normal) ||
        !GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor) ||
        !ReadViewerCorner(hwnd, dc, RGB(10, 20, 30)))
        return false;

    // Live configuration broadcast must redraw the already open image.
    changedAppearance.store(true);
    DWORD_PTR result = 0;
    if (!SendMessageTimeoutW(hwnd, kTestColorChange, 0, 0,
            SMTO_BLOCK | SMTO_ABORTIFHUNG, 1000, &result) ||
        !ReadViewerCorner(hwnd, dc, RGB(50, 60, 70)))
        return false;

    if (!SendMessageTimeoutW(hwnd, WM_KEYDOWN, VK_F11, 0,
            SMTO_BLOCK | SMTO_ABORTIFHUNG, 1000, &result))
        return false;
    RECT fullscreen{};
    if (!GetWindowRect(hwnd, &fullscreen) ||
        !EqualRect(&fullscreen, &monitor.rcMonitor) ||
        !(GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOPMOST) ||
        (GetWindowLongPtrW(hwnd, GWL_STYLE) & WS_CAPTION))
        return false;

    // Shrink-to-fit keeps the original size when the entire image fits.
    const COLORREF workspace = RGB(110, 120, 130);
    if (!ReadViewerCorner(hwnd, dc, workspace) ||
        !ExpectUnscaledFullscreenGif(hwnd, dc, workspace))
        return false;

    // The original double-click gesture must restore the window.
    if (!SendMessageTimeoutW(hwnd, WM_LBUTTONDBLCLK, MK_LBUTTON, 0,
            SMTO_BLOCK | SMTO_ABORTIFHUNG, 1000, &result))
        return false;
    RECT restored{};
    return GetWindowRect(hwnd, &restored) && EqualRect(&normal, &restored) &&
           !(GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOPMOST) &&
           (GetWindowLongPtrW(hwnd, GWL_STYLE) & WS_CAPTION) &&
           ReadViewerCorner(hwnd, dc, RGB(50, 60, 70));
}

bool TestGifPlayback()
{
    std::wstring path;
    if (!CreateGifFixture(path))
        return false;
    HANDLE ready = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!ready)
    {
        DeleteFileW(path.c_str());
        return false;
    }
    opened.store(nullptr);
    closed.store(0);
    changedAppearance.store(false);
    HANDLE lock = nullptr;
    BOOL lockOwner = FALSE, created = FALSE;
    std::atomic<unsigned> viewerResult{UINT_MAX};
    std::thread viewer([&] {
        viewerResult.store(pictview::wic::RunNativeViewerW(
            path.c_str(), GetModuleHandleW(nullptr), CW_USEDEFAULT, CW_USEDEFAULT,
            640, 480, SW_SHOWNORMAL, FALSE, TRUE, &lock, &lockOwner, ready, &created,
            OnOpen, OnClose, false, ReadTestColors, kTestColorChange));
    });
    const DWORD startup = WaitForSingleObject(ready, 15000);
    const HWND hwnd = opened.load();
    bool pass = startup == WAIT_OBJECT_0 && created && lockOwner &&
                lock && hwnd && IsWindow(hwnd);

    HDC screen = GetDC(nullptr);
    HDC dc = screen ? CreateCompatibleDC(screen) : nullptr;
    HBITMAP bitmap = dc ? CreateCompatibleBitmap(screen, 1024, 1024) : nullptr;
    HGDIOBJ original = bitmap ? SelectObject(dc, bitmap) : nullptr;
    if (screen)
        ReleaseDC(nullptr, screen);
    pass = pass && original && original != HGDI_ERROR;
    if (pass)
    {
        // Genuine timer ticks, not synthetic WM_TIMER messages, must
        // produce red -> green -> red. Manual seek freezes the image.
        pass = WaitForViewerColor(hwnd, dc, RGB(255, 0, 0)) &&
               WaitForViewerColor(hwnd, dc, RGB(0, 255, 0)) &&
               WaitForViewerColor(hwnd, dc, RGB(255, 0, 0));
        DWORD_PTR result = 0;
        if (pass)
            pass = SendMessageTimeoutW(hwnd, WM_KEYDOWN, VK_PRIOR, 0,
                        SMTO_BLOCK | SMTO_ABORTIFHUNG, 1000, &result) != 0;
        const ULONGLONG end = GetTickCount64() + 1100;
        while (pass && GetTickCount64() < end)
        {
            COLORREF pixel = CLR_INVALID;
            pass = ReadViewerPixel(hwnd, dc, pixel) && pixel == RGB(255, 0, 0);
            Sleep(30);
        }
        // Separate functional checks after the animation has been paused.
        const bool appearance = pass && TestViewerAppearance(hwnd, dc);
        std::puts(appearance ? "PASS: WIC live workspace colors, fullscreen and normal placement"
                             : "FAIL: WIC live workspace colors, fullscreen or normal placement");
        pass = pass && appearance;
    }

    if (hwnd && IsWindow(hwnd))
        PostMessageW(hwnd, WM_CLOSE, 0, 0);
    const DWORD released = lock ? WaitForSingleObject(lock, 15000) : WAIT_FAILED;
    // Do not free the drawing DC if a timed-out window message might still
    // be using it. The bounded wait also fails the test instead of hanging.
    if (WaitForSingleObject(viewer.native_handle(), 15000) != WAIT_OBJECT_0)
    {
        std::fputs("FAIL: GIF viewer thread did not terminate\n", stderr);
        std::exit(1);
    }
    viewer.join();
    if (original && original != HGDI_ERROR)
        SelectObject(dc, original);
    if (bitmap)
        DeleteObject(bitmap);
    if (dc)
        DeleteDC(dc);
    pass = pass && released == WAIT_OBJECT_0 && closed.load() == 1 &&
           viewerResult.load() == 0;
    if (lock)
        CloseHandle(lock);
    CloseHandle(ready);

    // Check both source integrity and release of the retained decoder's
    // read handle by opening the original file exclusively.
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, 0, nullptr,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    std::array<unsigned char, kPlaybackGif.size() + 1> bytes{};
    DWORD read = 0;
    bool unchanged = file != INVALID_HANDLE_VALUE &&
        ReadFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &read, nullptr) &&
        read == kPlaybackGif.size();
    if (file != INVALID_HANDLE_VALUE)
        CloseHandle(file);
    for (std::size_t i = 0; unchanged && i < kPlaybackGif.size(); ++i)
        unchanged = bytes[i] == kPlaybackGif[i];
    DeleteFileW(path.c_str());
    pass = pass && unchanged;
    std::puts(pass ? "PASS: GIF timed viewer playback, loop, manual seek and source lock"
                   : "FAIL: GIF timed viewer playback, loop, manual seek or source lock");
    return pass;
}
} // namespace

int main()
{
    // Arrange: a disposable image and the same synchronization objects that
    // the Salamander viewer interface supplies to its viewer thread.
    std::string path;
    if (!CreateBmpFixture(path))
    {
        std::fputs("FAIL: could not create BMP fixture\n", stderr);
        return 1;
    }
    HANDLE ready = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!ready)
    {
        DeleteFileA(path.c_str());
        return 1;
    }
    HANDLE lock = nullptr;
    BOOL lockOwner = FALSE;
    BOOL created = FALSE;
    std::atomic<unsigned> viewerResult{UINT_MAX};

    // Act: start the real viewer, wait for its thread-ready notification,
    // exercise key routes, then close the window through its message queue.
    std::thread viewer([&] {
        viewerResult.store(pictview::wic::RunNativeViewer(
            path.c_str(), GetModuleHandleW(nullptr),
            CW_USEDEFAULT, CW_USEDEFAULT, 640, 480,
            SW_SHOWNORMAL, FALSE, TRUE, &lock, &lockOwner, ready, &created,
            OnOpen, OnClose));
    });
    const DWORD startup = WaitForSingleObject(ready, 15000);
    const HWND window = opened.load();
    const bool started = startup == WAIT_OBJECT_0 && created && lockOwner &&
                         lock != nullptr && window && IsWindow(window);
    if (started)
    {
        PostMessageW(window, WM_KEYDOWN, 'R', 0);
        PostMessageW(window, WM_KEYDOWN, 'H', 0);
        PostMessageW(window, WM_KEYDOWN, 'V', 0);
        PostMessageW(window, WM_KEYDOWN, '0', 0);
        PostMessageW(window, WM_CLOSE, 0, 0);
    }
    else if (window)
        PostMessageW(window, WM_CLOSE, 0, 0);

    const DWORD released = lock ? WaitForSingleObject(lock, 15000) : WAIT_FAILED;
    if (viewer.joinable())
        viewer.join();

    // Assert: the window opens, closes, notifies host and releases its lock.
    const bool pass = started && released == WAIT_OBJECT_0 &&
                      closed.load() == 1 && viewerResult.load() == 0;
    if (!pass)
        std::fprintf(stderr,
            "FAIL: WIC HWND contract (started=%d, lock=%lu, closed=%d, result=%u)\n",
            started ? 1 : 0, static_cast<unsigned long>(released),
            closed.load(), viewerResult.load());
    if (lock)
        CloseHandle(lock);
    CloseHandle(ready);
    DeleteFileA(path.c_str());
    if (pass)
        std::puts("PASS: WIC viewer HWND, input, close and Salamander lock contract");
    const bool gifPass = TestGifPlayback();
    const bool squarePass = TestImageDisplayResolution(false);
    const bool aspectPass = TestImageDisplayResolution(true);
    std::puts(aspectPass ? "PASS: viewer respects non-square pixel resolution and rotation"
                         : "FAIL: viewer pixel extent with non-square resolution");
    std::puts(squarePass ? "PASS: viewer retains square pixel geometry without resolution"
                         : "FAIL: viewer pixel extent without resolution");
    return pass && gifPass && squarePass && aspectPass ? 0 : 1;
}

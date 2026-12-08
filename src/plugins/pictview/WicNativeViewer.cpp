// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "WicNativeViewer.h"
#include "WicBitmapPresenter.h"
#include "WicImageDecoder.h"
#include "WicImageTransforms.h"
#include "WicImageWriter.h"
#include "WicImageClipboard.h"

#include <commdlg.h>
#pragma comment(lib, "comdlg32.lib")

#include <algorithm>
#include <climits>
#include <cstring>
#include <new>
#include <string>
#include <utility>

namespace pictview::wic
{
namespace
{
constexpr wchar_t kViewerClass[] = L"OpenSalamander.PictView.WIC";
constexpr int kMinimumZoom = 25;
constexpr int kMaximumZoom = 400;

struct WindowState
{
    DecodedImage image;
    std::vector<std::uint8_t> opaque;
    std::wstring path;
    UINT frame = 0;
    UINT frameCount = 0;
    UINT frameDelayMs = 0;
    GifFrameSequence gif;
    bool animationPlaying = false;
    UINT_PTR animationTimer = 0;
    UINT_PTR nextTimerId = 0;
    bool autoRotate = false;
    NativeViewerColors colors;
    ViewerColorProvider readColors = nullptr;
    UINT colorChangeMessage = 0;
    bool fullScreen = false;
    WINDOWPLACEMENT savedPlacement{};
    LONG_PTR savedStyle = 0;
    bool savedTopmost = false;
    bool savedFit = true;
    int savedZoom = 100;
    bool fit = true;
    int zoom = 100;
    HANDLE closedEvent = nullptr; // caller owns this handle
    void (*onClose)(HWND) = nullptr;
    bool registeredWithHost = false;
};

COLORREF WorkspaceColor(const NativeViewerColors& colors, bool fullScreen) noexcept
{
    return fullScreen ? colors.fullWorkspace : colors.workspace;
}

COLORREF ImageBackground(const NativeViewerColors& colors, bool fullScreen,
                         UINT frameDelayMs) noexcept
{
    // The historical GIF sequence simplifier composites over workspace;
    // ordinary transparent images use the separate transparency color.
    if (frameDelayMs)
        return WorkspaceColor(colors, fullScreen);
    return fullScreen ? colors.fullTransparent : colors.transparent;
}

bool Recompose(const WindowState& state, const NativeViewerColors& colors,
               bool fullScreen, std::vector<std::uint8_t>& opaque) noexcept
{
    return SUCCEEDED(PrepareOpaqueBgra(state.image, opaque,
        ImageBackground(colors, fullScreen, state.frameDelayMs)));
}

void RefreshColors(HWND hwnd, WindowState& state) noexcept
{
    if (!state.readColors)
        return;
    const auto colors = state.readColors();
    std::vector<std::uint8_t> opaque;
    if (Recompose(state, colors, state.fullScreen, opaque))
    {
        state.colors = colors;
        state.opaque = std::move(opaque);
        InvalidateRect(hwnd, nullptr, FALSE);
    }
}

// Decode a frame transactionally. On failure the displayed frame is retained.
bool LoadFrame(WindowState& state, UINT index)
{
    DecodedImage next;
    UINT frameCount = 0, delay = 0;
    const HRESULT hr = state.gif.IsOpen()
        ? state.gif.ReadFrame(index, next, frameCount, delay)
        : DecodeFrame(state.path.c_str(), index, next, &frameCount, state.autoRotate, &delay);
    if (FAILED(hr))
        return false;
    std::vector<std::uint8_t> opaque;
    if (FAILED(PrepareOpaqueBgra(next, opaque,
            ImageBackground(state.colors, state.fullScreen, delay))))
        return false;
    state.image = std::move(next);
    state.opaque = std::move(opaque);
    state.frame = index;
    state.frameCount = frameCount;
    state.frameDelayMs = delay;
    return true;
}

// One-shot scheduling: a fresh timer ID makes already queued messages from
// stopped timers harmless. All state is owned by the viewer's HWND thread.
void DisarmAnimation(HWND hwnd, WindowState& state) noexcept
{
    if (state.animationTimer)
    {
        KillTimer(hwnd, state.animationTimer);
        state.animationTimer = 0;
    }
}

void StopAnimation(HWND hwnd, WindowState& state) noexcept
{
    state.animationPlaying = false;
    DisarmAnimation(hwnd, state);
}

void ArmAnimation(HWND hwnd, WindowState& state) noexcept
{
    DisarmAnimation(hwnd, state);
    if (!state.animationPlaying || !state.gif.IsOpen() ||
        state.frameCount < 2 || state.frameDelayMs == 0)
        return;
    if (++state.nextTimerId == 0)
        ++state.nextTimerId;
    state.animationTimer = SetTimer(hwnd, state.nextTimerId, state.frameDelayMs, nullptr);
    if (!state.animationTimer)
        state.animationPlaying = false;
}

// Changes only the current in-memory frame. On failure, the displayed image
// and compositor pixels remain unchanged; the source file is never modified.
bool TransformFrame(WindowState& state, ImageTransform operation) noexcept
{
    try
    {
        DecodedImage transformed = state.image;
        if (FAILED(TransformImage(transformed, operation)))
            return false;
        std::vector<std::uint8_t> opaque;
        if (FAILED(PrepareOpaqueBgra(transformed, opaque,
                ImageBackground(state.colors, state.fullScreen, state.frameDelayMs))))
            return false;
        state.image = std::move(transformed);
        state.opaque = std::move(opaque);
        return true;
    }
    catch (...)
    {
        return false;
    }
}

// Save Copy is deliberately non-destructive: existing paths are rejected by
// CREATE_NEW in SaveNewImage, regardless of races or dialog behavior.
void SaveCopy(HWND hwnd, const WindowState& state) noexcept
{
    try
    {
        std::vector<wchar_t> path(32768, L'\0');
        static constexpr wchar_t filters[] =
            L"PNG (*.png)\0*.png\0"
            L"JPEG (*.jpg)\0*.jpg;*.jpeg\0"
            L"Bitmap (*.bmp)\0*.bmp\0"
            L"TIFF (*.tif)\0*.tif;*.tiff\0\0";

        OPENFILENAMEW dialog{};
        dialog.lStructSize = sizeof(dialog);
        dialog.hwndOwner = hwnd;
        dialog.lpstrFilter = filters;
        dialog.nFilterIndex = 1;
        dialog.lpstrFile = path.data();
        dialog.nMaxFile = static_cast<DWORD>(path.size());
        dialog.lpstrDefExt = nullptr; // extension depends on selected encoder
        dialog.lpstrTitle = L"Save a copy (existing files will not be replaced)";
        dialog.Flags = OFN_EXPLORER | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
        if (!GetSaveFileNameW(&dialog))
            return;

        ImageFileFormat format = ImageFileFormat::Png;
        switch (dialog.nFilterIndex)
        {
        case 1: format = ImageFileFormat::Png; break;
        case 2: format = ImageFileFormat::Jpeg; break;
        case 3: format = ImageFileFormat::Bmp; break;
        case 4: format = ImageFileFormat::Tiff; break;
        default: return;
        }

        std::wstring destination(path.data());
        if (!PrepareExportPath(destination, format))
        {
            MessageBoxW(hwnd,
                L"The destination extension must match the selected image format.",
                L"PictView", MB_OK | MB_ICONERROR);
            return;
        }
        const HRESULT hr = SaveNewImage(destination.c_str(), state.image, format);
        if (FAILED(hr))
        {
            const bool exists =
                hr == HRESULT_FROM_WIN32(ERROR_FILE_EXISTS) ||
                hr == HRESULT_FROM_WIN32(ERROR_ALREADY_EXISTS);
            MessageBoxW(hwnd,
                exists ? L"The destination already exists. Choose a new file name."
                       : L"Image export failed. The source file was not modified.",
                L"PictView", MB_OK | MB_ICONERROR);
        }
    }
    catch (...)
    {
        MessageBoxW(hwnd, L"Image export failed. The source file was not modified.",
                    L"PictView", MB_OK | MB_ICONERROR);
    }
}

// Draws a decoded image without retaining any GDI resources between paints.
void DrawImage(WindowState& state, HWND hwnd, HDC dc)
{
    if (!dc)
        return;

    RECT client{};
    GetClientRect(hwnd, &client);
    const COLORREF oldColor = SetDCBrushColor(dc, WorkspaceColor(state.colors, state.fullScreen));
    if (oldColor != CLR_INVALID)
    {
        FillRect(dc, &client, reinterpret_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        SetDCBrushColor(dc, oldColor);
    }
    else
        FillRect(dc, &client, reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1));

    RECT destination = client;
    if (!state.fit)
    {
        const std::int64_t w = static_cast<std::int64_t>(state.image.width) * state.zoom / 100;
        const std::int64_t h = static_cast<std::int64_t>(state.image.height) * state.zoom / 100;
        if (w > 0 && h > 0 && w <= INT_MAX && h <= INT_MAX)
        {
            const std::int64_t cw = static_cast<std::int64_t>(client.right) - client.left;
            const std::int64_t ch = static_cast<std::int64_t>(client.bottom) - client.top;
            const std::int64_t x = (cw - w) / 2;
            const std::int64_t y = (ch - h) / 2;
            if (x >= INT_MIN && x + w <= INT_MAX && y >= INT_MIN && y + h <= INT_MAX)
            {
                destination = {static_cast<LONG>(x), static_cast<LONG>(y),
                               static_cast<LONG>(x + w), static_cast<LONG>(y + h)};
            }
            else
                FitImage(state.image.width, state.image.height, client, destination, false);
        }
        else
            FitImage(state.image.width, state.image.height, client, destination, false);
    }
    else
        FitImage(state.image.width, state.image.height, client, destination, false);

    PaintOpaqueBgraAt(dc, destination, state.image.width,
                      state.image.height, state.image.stride, state.opaque);
}

void Paint(WindowState& state, HWND hwnd)
{
    PAINTSTRUCT paint{};
    HDC dc = BeginPaint(hwnd, &paint);
    if (dc)
        DrawImage(state, hwnd, dc);
    EndPaint(hwnd, &paint);
}

bool SetViewerStyle(HWND hwnd, LONG_PTR style) noexcept
{
    SetLastError(ERROR_SUCCESS);
    return SetWindowLongPtrW(hwnd, GWL_STYLE, style) != 0 ||
           GetLastError() == ERROR_SUCCESS;
}

// Preserve the normal placement, topmost option and zoom while using the
// complete current monitor in the original F11/double-click fullscreen mode.
void ToggleFullScreen(HWND hwnd, WindowState& state) noexcept
{
    std::vector<std::uint8_t> opaque;
    const bool entering = !state.fullScreen;
    if (!Recompose(state, state.colors, entering, opaque))
        return;

    constexpr UINT frameFlags = SWP_FRAMECHANGED | SWP_NOOWNERZORDER | SWP_NOACTIVATE;
    if (entering)
    {
        WINDOWPLACEMENT placement{};
        placement.length = sizeof(placement);
        MONITORINFO monitor{};
        monitor.cbSize = sizeof(monitor);
        if (!GetWindowPlacement(hwnd, &placement) ||
            !GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor))
            return;

        const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        const bool topmost = (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0;
        const LONG_PTR fullscreenStyle = (style & ~static_cast<LONG_PTR>(WS_OVERLAPPEDWINDOW)) |
                                         static_cast<LONG_PTR>(WS_POPUP);
        if (!SetViewerStyle(hwnd, fullscreenStyle))
            return;
        const RECT& rect = monitor.rcMonitor;
        if (!SetWindowPos(hwnd, HWND_TOPMOST, rect.left, rect.top,
                          rect.right - rect.left, rect.bottom - rect.top, frameFlags))
        {
            SetViewerStyle(hwnd, style);
            SetWindowPos(hwnd, topmost ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0,
                         frameFlags | SWP_NOMOVE | SWP_NOSIZE);
            SetWindowPlacement(hwnd, &placement);
            return;
        }

        state.savedPlacement = placement;
        state.savedStyle = style;
        state.savedTopmost = topmost;
        state.savedFit = state.fit;
        state.savedZoom = state.zoom;
        state.fit = true;
        state.zoom = 100;
    }
    else
    {
        const LONG_PTR fullscreenStyle = GetWindowLongPtrW(hwnd, GWL_STYLE);
        RECT fullscreenRect{};
        if (!GetWindowRect(hwnd, &fullscreenRect) ||
            !SetViewerStyle(hwnd, state.savedStyle))
            return;
        if (!SetWindowPos(hwnd, state.savedTopmost ? HWND_TOPMOST : HWND_NOTOPMOST,
                          0, 0, 0, 0, frameFlags | SWP_NOMOVE | SWP_NOSIZE) ||
            !SetWindowPlacement(hwnd, &state.savedPlacement))
        {
            // If restoration fails, restore the actual fullscreen geometry
            // and keep its corresponding pixel/zoom state.
            SetViewerStyle(hwnd, fullscreenStyle);
            SetWindowPos(hwnd, HWND_TOPMOST, fullscreenRect.left, fullscreenRect.top,
                         fullscreenRect.right - fullscreenRect.left,
                         fullscreenRect.bottom - fullscreenRect.top, frameFlags);
            return;
        }
        state.fit = state.savedFit;
        state.zoom = state.savedZoom;
    }
    state.fullScreen = entering;
    state.opaque = std::move(opaque);
    InvalidateRect(hwnd, nullptr, FALSE);
}

// The HWND has a stack-owned state whose lifetime ends only after DestroyWindow.
LRESULT CALLBACK ViewerProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    auto* state = reinterpret_cast<WindowState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (message == WM_NCCREATE)
    {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                          reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        // Let USER32 initialize the native caption from CREATESTRUCTW.
        // Returning TRUE directly skips the default WM_NCCREATE handling.
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    if (state && state->colorChangeMessage && message == state->colorChangeMessage)
    {
        RefreshColors(hwnd, *state);
        return 0;
    }

    switch (message)
    {
    case WM_ERASEBKGND:
        return 1; // WM_PAINT fills the background before blitting
    case WM_PAINT:
        if (state)
        {
            Paint(*state, hwnd);
            return 0;
        }
        break;
    case WM_PRINTCLIENT:
        if (state && (lParam & PRF_CLIENT))
        {
            DrawImage(*state, hwnd, reinterpret_cast<HDC>(wParam));
            return 0;
        }
        break;
    case WM_TIMER:
        if (state && state->animationTimer && wParam == state->animationTimer)
        {
            DisarmAnimation(hwnd, *state);
            if (state->animationPlaying && state->frameCount > 1)
            {
                const UINT next = state->frame + 1 < state->frameCount ? state->frame + 1 : 0;
                if (LoadFrame(*state, next))
                {
                    InvalidateRect(hwnd, nullptr, FALSE);
                    UpdateWindow(hwnd);
                    ArmAnimation(hwnd, *state);
                }
                else
                    StopAnimation(hwnd, *state);
            }
            return 0;
        }
        break;
    case WM_SIZE:
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_LBUTTONDBLCLK:
        if (state && !(wParam & (MK_CONTROL | MK_SHIFT)))
        {
            ToggleFullScreen(hwnd, *state);
            return 0;
        }
        break;
    case WM_MOUSEWHEEL:
        if (state)
        {
            state->fit = false;
            state->zoom = std::clamp(state->zoom +
                (GET_WHEEL_DELTA_WPARAM(wParam) > 0 ? 25 : -25),
                kMinimumZoom, kMaximumZoom);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        break;
    case WM_KEYDOWN:
        if (state)
        {
            switch (wParam)
            {
            case VK_ESCAPE:
                DestroyWindow(hwnd);
                return 0;
            case VK_F11:
                if ((lParam & (1L << 30)) == 0) // ignore key autorepeat
                    ToggleFullScreen(hwnd, *state);
                return 0;
            case VK_ADD:
            case VK_OEM_PLUS:
                state->fit = false;
                state->zoom = (std::min)(kMaximumZoom, state->zoom + 25);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            case VK_SUBTRACT:
            case VK_OEM_MINUS:
                state->fit = false;
                state->zoom = (std::max)(kMinimumZoom, state->zoom - 25);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            case VK_NEXT:
            case VK_PRIOR:
            {
                // Manual navigation must leave the selected frame stable.
                StopAnimation(hwnd, *state);
                const UINT next = wParam == VK_NEXT ? state->frame + 1 :
                                  (state->frame > 0 ? state->frame - 1 : state->frame);
                if (next < state->frameCount && next != state->frame &&
                    LoadFrame(*state, next))
                {
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
                return 0;
            }
            case 'V':
                if (GetKeyState(VK_CONTROL) < 0)
                {
                    try
                    {
                        DecodedImage image;
                        if (SUCCEEDED(PasteImageFromClipboard(hwnd, image)))
                        {
                            std::vector<std::uint8_t> opaque;
                            if (SUCCEEDED(PrepareOpaqueBgra(image, opaque,
                                    ImageBackground(state->colors, state->fullScreen, 0))))
                            {
                                // Allocate the title/path before replacing either
                                // pixel buffer, keeping allocation failures atomic.
                                std::wstring clipboardPath(L"Clipboard");
                                StopAnimation(hwnd, *state);
                                state->gif.Reset();
                                state->frameDelayMs = 0;
                                state->path = std::move(clipboardPath);
                                state->image = std::move(image);
                                state->opaque = std::move(opaque);
                                state->frame = 0;
                                state->frameCount = 1;
                                state->fit = true;
                                state->zoom = 100;
                                SetWindowTextW(hwnd, L"PictView - Clipboard (unsaved)");
                                InvalidateRect(hwnd, nullptr, FALSE);
                                return 0;
                            }
                        }
                    }
                    catch (...)
                    {
                        // Never propagate C++ exceptions through the HWND callback.
                    }
                    MessageBoxW(hwnd,
                        L"Clipboard does not contain a supported 24/32-bit bitmap.",
                        L"PictView", MB_OK | MB_ICONERROR);
                    return 0;
                }
                if (TransformFrame(*state, ImageTransform::FlipVertical))
                {
                    StopAnimation(hwnd, *state);
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
                return 0;
            case 'C':
                if (GetKeyState(VK_CONTROL) < 0)
                {
                    if (FAILED(CopyImageToClipboard(hwnd, state->image)))
                        MessageBoxW(hwnd, L"Could not copy image to clipboard.",
                                    L"PictView", MB_OK | MB_ICONERROR);
                    return 0;
                }
                break;
            case 'S':
                if (GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_SHIFT) < 0)
                {
                    // Common dialogs run a nested message loop. Freeze the
                    // exported frame and rearm only after the dialog closes.
                    DisarmAnimation(hwnd, *state);
                    SaveCopy(hwnd, *state);
                    if (IsWindow(hwnd))
                        ArmAnimation(hwnd, *state);
                    return 0;
                }
                break;
            case 'R':
                if (TransformFrame(*state,
                                   GetKeyState(VK_SHIFT) < 0 ?
                                       ImageTransform::RotateCounterclockwise :
                                       ImageTransform::RotateClockwise))
                {
                    StopAnimation(hwnd, *state);
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
                return 0;
            case 'H':
                if (TransformFrame(*state, ImageTransform::FlipHorizontal))
                {
                    StopAnimation(hwnd, *state);
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
                return 0;
            case '0':
                state->fit = true;
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
        }
        break;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        if (state)
            StopAnimation(hwnd, *state);
        PostQuitMessage(0);
        return 0;
    case WM_NCDESTROY:
        if (state)
        {
            // The host may delete/move the source as soon as its lock is
            // signaled. Release the retained read-only decoder first.
            state->gif.Reset();
            if (state->registeredWithHost && state->onClose)
                state->onClose(hwnd);
            if (state->closedEvent)
                SetEvent(state->closedEvent);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
        }
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

// Register once per plugin instance; concurrent viewers may observe an already
// registered class, which is not a failure.
bool RegisterViewer(HINSTANCE instance)
{
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.hInstance = instance;
    wc.lpszClassName = kViewerClass;
    wc.lpfnWndProc = ViewerProc;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    return RegisterClassExW(&wc) != 0 ||
           GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}
} // namespace

bool ConvertSdkPath(const char* path, std::wstring& output) noexcept
{
    output.clear();
    if (!path || !*path)
        return false;
    try
    {
        const std::size_t length = std::strlen(path);
        if (length > 32760)
            return false;
        const int count = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS,
                                               path, -1, nullptr, 0);
        if (count <= 1)
            return false;

        std::wstring wide(static_cast<std::size_t>(count), L'\0');
        if (MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS,
                                path, -1, wide.data(), count) != count)
            return false;

        const bool isUtf8Acp = GetACP() == CP_UTF8;
        BOOL usedDefault = FALSE;
        const DWORD flags = isUtf8Acp ? WC_ERR_INVALID_CHARS : WC_NO_BEST_FIT_CHARS;
        const int bytes = WideCharToMultiByte(CP_ACP, flags, wide.c_str(), count,
                                               nullptr, 0, nullptr,
                                               isUtf8Acp ? nullptr : &usedDefault);
        if (bytes <= 0 || usedDefault)
            return false;
        std::string check(static_cast<std::size_t>(bytes), '\0');
        if (WideCharToMultiByte(CP_ACP, flags, wide.c_str(), count,
                                check.data(), bytes, nullptr,
                                isUtf8Acp ? nullptr : &usedDefault) != bytes ||
            usedDefault || check != std::string(path, length + 1))
            return false;

        wide.pop_back(); // remove terminator owned by std::wstring
        output = std::move(wide);
        return true;
    }
    catch (...)
    {
        output.clear();
        return false;
    }
}

static unsigned RunNativeViewerImpl(const char* path, const wchar_t* widePath, HINSTANCE instance,
                         int left, int top, int width, int height,
                         UINT showCommand, BOOL alwaysOnTop,
                         BOOL returnLock, HANDLE* lock, BOOL* lockOwner,
                         HANDLE ready, BOOL* created,
                         void (*onOpen)(HWND), void (*onClose)(HWND),
                         bool autoRotate, ViewerColorProvider readColors,
                         UINT colorChangeMessage) noexcept
{
    if (!ready || !created)
        return 1;
    *created = FALSE;
    if (returnLock && (!lock || !lockOwner))
    {
        SetEvent(ready);
        return 1;
    }
    if (returnLock)
    {
        *lock = nullptr;
        *lockOwner = FALSE;
    }

    bool notified = false;
    HANDLE localLock = nullptr;
    HWND hwnd = nullptr;
    // Declare the apartment guard before the state so the retained GIF
    // decoder is released before CoUninitialize, including early exits.
    struct Apartment
    {
        HRESULT result = E_FAIL;
        ~Apartment() { if (SUCCEEDED(result)) CoUninitialize(); }
    } apartment;
    WindowState state;
    auto notify = [&]() {
        if (!notified)
        {
            notified = true;
            SetEvent(ready);
        }
    };

    try
    {
        state.autoRotate = autoRotate;
        state.readColors = readColors;
        state.colorChangeMessage = colorChangeMessage;
        if (readColors)
            state.colors = readColors();
        else
            state.colors.workspace = GetSysColor(COLOR_WINDOW);
        if (widePath && *widePath)
            state.path.assign(widePath);
        else if (!ConvertSdkPath(path, state.path))
        {
            notify();
            return 1;
        }

        apartment.result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        if (FAILED(apartment.result) && apartment.result != RPC_E_CHANGED_MODE)
        {
            notify();
            return 1;
        }

        if (!LoadFrame(state, 0) || !RegisterViewer(instance))
        {
            notify();
            return 1;
        }

        if (state.frameDelayMs != 0 && state.frameCount > 1 &&
            state.gif.Open(state.path.c_str()) == S_OK)
        {
            // Decode from the same retained source used by subsequent timer
            // ticks. If this fails, retain the original valid still frame.
            if (LoadFrame(state, 0))
                state.animationPlaying = true;
            else
                state.gif.Reset();
        }

        if (returnLock)
        {
            localLock = CreateEventW(nullptr, FALSE, FALSE, nullptr);
            if (!localLock)
            {
                notify();
                return 1;
            }
            state.closedEvent = localLock;
        }
        state.onClose = onClose;

        hwnd = CreateWindowExW(alwaysOnTop ? WS_EX_TOPMOST : 0,
                               kViewerClass, state.path.c_str(),
                               WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                               left, top, width > 0 ? width : 800,
                               height > 0 ? height : 600,
                               nullptr, nullptr, instance, &state);
        if (!hwnd)
        {
            if (localLock)
                CloseHandle(localLock);
            notify();
            return 1;
        }

        if (onOpen)
        {
            onOpen(hwnd);
            state.registeredWithHost = true;
        }
        if (returnLock)
        {
            *lock = localLock; // host owns the HANDLE from here
            *lockOwner = TRUE;
        }
        *created = TRUE;
        notify();

        ShowWindow(hwnd, showCommand);
        UpdateWindow(hwnd);
        ArmAnimation(hwnd, state);
        MSG message{};
        while (GetMessageW(&message, nullptr, 0, 0) > 0)
        {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        if (IsWindow(hwnd))
            DestroyWindow(hwnd);
        return 0;
    }
    catch (...)
    {
        if (hwnd && IsWindow(hwnd))
            DestroyWindow(hwnd);
        else if (localLock)
            CloseHandle(localLock);
        notify();
        return 1;
    }
}

unsigned RunNativeViewer(const char* path, HINSTANCE instance,
                         int left, int top, int width, int height,
                         UINT showCommand, BOOL alwaysOnTop,
                         BOOL returnLock, HANDLE* lock, BOOL* lockOwner,
                         HANDLE ready, BOOL* created,
                         void (*onOpen)(HWND), void (*onClose)(HWND),
                         bool autoRotate, ViewerColorProvider readColors,
                         UINT colorChangeMessage) noexcept
{
    return RunNativeViewerImpl(path, nullptr, instance, left, top, width, height,
                               showCommand, alwaysOnTop, returnLock, lock, lockOwner,
                               ready, created, onOpen, onClose, autoRotate,
                               readColors, colorChangeMessage);
}

unsigned RunNativeViewerW(const wchar_t* path, HINSTANCE instance,
                          int left, int top, int width, int height,
                          UINT showCommand, BOOL alwaysOnTop,
                          BOOL returnLock, HANDLE* lock, BOOL* lockOwner,
                          HANDLE ready, BOOL* created,
                          void (*onOpen)(HWND), void (*onClose)(HWND),
                          bool autoRotate, ViewerColorProvider readColors,
                         UINT colorChangeMessage) noexcept
{
    return RunNativeViewerImpl(nullptr, path, instance, left, top, width, height,
                               showCommand, alwaysOnTop, returnLock, lock, lockOwner,
                               ready, created, onOpen, onClose, autoRotate,
                               readColors, colorChangeMessage);
}

void UnregisterNativeViewerClass(HINSTANCE instance) noexcept
{
    UnregisterClassW(kViewerClass, instance);
}
} // namespace pictview::wic

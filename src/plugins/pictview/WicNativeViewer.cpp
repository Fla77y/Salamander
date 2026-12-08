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
// Historical PictView fixed-point zoom scale, 2^(1/3) steps and limits.
constexpr int kZoomScale = 100000;
constexpr int kZoomStep = 1259;
constexpr int kMinimumZoom = 50;
constexpr int kMaximumZoom = 16 * kZoomScale;
enum class ZoomLayout { Fit, Width, Percent };
enum class ViewerTool { Hand, Select, Zoom, Pipette };

struct WindowState
{
    DecodedImage image;
    std::vector<std::uint8_t> opaque;
    std::wstring path;
    std::wstring caption; // last successfully published title
    bool hasFileSource = true;
    UINT frame = 0;
    UINT frameCount = 0;
    UINT frameDelayMs = 0;
    GifFrameSequence gif;
    bool animationPlaying = false;
    UINT_PTR animationTimer = 0;
    UINT_PTR nextTimerId = 0;
    bool autoRotate = false;
    NativeViewerNavigation navigation;
    bool sourceSelectionKnown = false, sourceSelected = false;
    bool navigationProbed = false, sourceAvailable = true;
    bool previousFile = true, nextFile = true;
    bool previousSelected = true, nextSelected = true;
    bool viewerReady = false;
    ViewerInputPolicyProvider readInputPolicy = nullptr;
    NativeViewerColors colors;
    ViewerColorProvider readColors = nullptr;
    UINT colorChangeMessage = 0;
    bool fullScreen = false;
    WINDOWPLACEMENT savedPlacement{};
    LONG_PTR savedStyle = 0;
    bool savedTopmost = false;
    ZoomLayout savedLayout = ZoomLayout::Fit;
    int savedZoom = kZoomScale;
    int savedScrollX = 0, savedScrollY = 0;
    ZoomLayout layout = ZoomLayout::Fit;
    int zoom = kZoomScale;
    int drawWidth = 0, drawHeight = 0;
    int pageWidth = 0, pageHeight = 0, viewportTop = 0;
    int scrollX = 0, scrollY = 0;
    bool updatingLayout = false;
    bool draggingImage = false;
    bool fileDialogActive = false;
    POINT dragPosition{};
    ViewerTool tool = ViewerTool::Hand;
    HWND pipetteWindow = nullptr;
    HWND histogramWindow = nullptr; // borrowed during the modal histogram
    // Released only after the viewer's nested modal loop has unwound.
    void* printContext = nullptr;
    void (*releasePrintContext)(void*) noexcept = nullptr;
    HWND statusBar = nullptr, horizontalBar = nullptr, verticalBar = nullptr;
    HWND menuBar = nullptr;
    void* menuContext = nullptr;
    void (*releaseMenuBar)(void*) noexcept = nullptr;
    void* statusContext = nullptr;
    bool statusVisible = false;
    void (*releaseStatusBar)(void*) noexcept = nullptr;
    ~WindowState()
    {
        if (printContext && releasePrintContext) releasePrintContext(printContext);
        if (statusContext && releaseStatusBar) releaseStatusBar(statusContext);
        if (menuContext && releaseMenuBar) releaseMenuBar(menuContext);
    }
    char pipetteText[512]{}; // borrowed by the original tooltip window
    RECT selection{}; // half-open, in original image pixels
    bool regionDragging = false;
    bool regionMoved = false;
    POINT regionPress{}, regionAnchor{}, regionCursor{}, regionLast{};
    UINT_PTR regionTimer = 0;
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

std::wstring ViewerString(HINSTANCE module, UINT id)
{
    LPWSTR resource = nullptr;
    const int length = module && id
        ? LoadStringW(module, id, reinterpret_cast<LPWSTR>(&resource), 0) : 0;
    return length > 0 && resource
        ? std::wstring(resource, static_cast<std::size_t>(length)) : std::wstring{};
}

// Only presentation strips the Win32 extended prefix. The decoder and host
// callbacks continue to receive the original exact identity.
std::wstring DisplaySource(const WindowState& state, bool showFullPath)
{
    if (!showFullPath)
    {
        const auto leaf = state.path.find_last_of(L'\\');
        return leaf == std::wstring::npos ? state.path : state.path.substr(leaf + 1);
    }
    if (state.path.compare(0, 8, L"\\\\?\\UNC\\") == 0)
        return L"\\\\" + state.path.substr(8);
    if (state.path.compare(0, 4, L"\\\\?\\") == 0 &&
        state.path.size() >= 7 && state.path[5] == L':' && state.path[6] == L'\\')
        return state.path.substr(4);
    return state.path;
}

std::wstring SourceColorLabel(const DecodedImage& image, const NativeViewerInputPolicy& policy)
{
    const auto& colors = image.sourceColors;
    if (colors.cmyk)
    {
        auto label = ViewerString(policy.languageModule, policy.cmykLabel);
        return label.empty() ? L"CMYK" : label;
    }
    if (colors.colorCount)
    {
        std::wstring label;
        if (policy.formatColorCount && policy.formatColorCount(colors.colorCount, label))
            return label;
        return std::to_wstring(colors.colorCount) +
               (colors.colorCount == 1 ? L" color" : L" colors");
    }
    if (colors.bitsPerPixel)
        return std::to_wstring(colors.bitsPerPixel) + L" bpp";
    return L"BGRA";
}

// The original language templates contain ordered %s/%d/%i and %%.
// Substitute typed values rather than using a fixed MAX_PATH printf buffer
// or letting an unexpected translation format consume a wrong vararg type.
bool ExpandViewerTitle(const std::wstring& pattern, const wchar_t* expected,
                       const std::vector<std::wstring>& values, std::wstring& result)
{
    std::wstring next;
    std::size_t argument = 0;
    for (std::size_t i = 0; i < pattern.size(); ++i)
    {
        if (pattern[i] != L'%')
        {
            next.push_back(pattern[i]);
            continue;
        }
        if (++i == pattern.size())
            return false;
        const wchar_t type = pattern[i];
        if (type == L'%')
        {
            next.push_back(L'%');
            continue;
        }
        if (argument >= values.size() ||
            (expected[argument] == L's' ? type != L's' :
             type != L'd' && type != L'i' && type != L'u'))
            return false;
        next.append(values[argument++]);
    }
    if (argument != values.size())
        return false;
    result.swap(next);
    return true;
}

std::wstring ViewerTitle(const WindowState& state)
{
    if (!state.readInputPolicy)
        return state.hasFileSource ? state.path : L"PictView - Clipboard (unsaved)";
    const auto policy = state.readInputPolicy();
    std::wstring name = state.hasFileSource ? DisplaySource(state, policy.showFullPath) :
        ViewerString(policy.languageModule, policy.clipboardLabel);
    if (name.empty() && !state.hasFileSource)
        name = L"<Clipboard>";
    // A caller that only supplies input settings has not opted into the
    // plug-in's localized title templates.
    if (!policy.titleSingle)
        return state.hasFileSource ? name : L"PictView - Clipboard (unsaved)";
    auto plugin = ViewerString(policy.languageModule, policy.pluginName);
    if (plugin.empty())
        plugin = L"PictView";
    const std::int64_t zoomPercent = state.layout == ZoomLayout::Percent
        ? state.zoom / (kZoomScale / 100) :
          state.drawWidth > 0 && state.image.width
              ? static_cast<std::int64_t>(state.drawWidth) * 100 / state.image.width : 100;
    std::vector<std::wstring> values{
        std::move(name), std::to_wstring(state.image.width), std::to_wstring(state.image.height),
        SourceColorLabel(state.image, policy)};
    const bool multiple = state.frameCount > 1;
    if (multiple)
    {
        values.push_back(std::to_wstring(static_cast<std::uint64_t>(state.frame) + 1));
        values.push_back(std::to_wstring(state.frameCount));
    }
    values.push_back(std::to_wstring(zoomPercent));
    values.push_back(std::move(plugin));
    const auto pattern = ViewerString(policy.languageModule,
                                      multiple ? policy.titleMulti : policy.titleSingle);
    const wchar_t* types = multiple ? L"sddsddis" : L"sddsis";
    std::wstring title;
    if (!ExpandViewerTitle(pattern, types, values, title))
    {
        const std::wstring fallback = multiple
            ? L"%s (%d x %d x %s [%d of %d] - %i%%) - %s"
            : L"%s (%d x %d x %s - %i%%) - %s";
        ExpandViewerTitle(fallback, types, values, title);
    }
    return title;
}

void RefreshTitle(HWND hwnd, WindowState& state) noexcept
{
    try
    {
        auto title = ViewerTitle(state);
        if (title != state.caption && SetWindowTextW(hwnd, title.c_str()))
            state.caption.swap(title);
    }
    catch (...)
    {
        // Keep the existing caption if allocation fails.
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
    if (state.image.width != next.width || state.image.height != next.height)
        state.selection = {};
    state.image = std::move(next);
    state.opaque = std::move(opaque);
    state.frame = index;
    state.frameCount = frameCount;
    state.frameDelayMs = delay;
    return true;
}

// Prepare the first frame and retained GIF state together. A valid still
// frame remains available if opening the animation decoder fails.
bool LoadSource(WindowState& state)
{
    if (!LoadFrame(state, 0))
        return false;
    if (state.frameDelayMs && state.frameCount > 1 &&
        state.gif.Open(state.path.c_str()) == S_OK)
    {
        if (LoadFrame(state, 0))
            state.animationPlaying = true;
        else
            state.gif.Reset();
    }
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
        // Preserve the selected original pixels under the same half-open
        // coordinate transformation as the decoded bitmap.
        if (!IsRectEmpty(&state.selection))
        {
            const RECT r = state.selection;
            const LONG width = static_cast<LONG>(state.image.width);
            const LONG height = static_cast<LONG>(state.image.height);
            switch (operation)
            {
            case ImageTransform::RotateClockwise:
                state.selection = {height - r.bottom, r.left, height - r.top, r.right};
                break;
            case ImageTransform::RotateCounterclockwise:
                state.selection = {r.top, width - r.right, r.bottom, width - r.left};
                break;
            case ImageTransform::FlipHorizontal:
                state.selection = {width - r.right, r.top, width - r.left, r.bottom};
                break;
            case ImageTransform::FlipVertical:
                state.selection = {r.left, height - r.bottom, r.right, height - r.top};
                break;
            case ImageTransform::Rotate180:
                state.selection = {width - r.right, height - r.bottom,
                                   width - r.left, height - r.top};
                break;
            }
        }
        state.image = std::move(transformed);
        state.opaque = std::move(opaque);
        return true;
    }
    catch (...)
    {
        return false;
    }
}

// The original Crop command is an in-memory operation, not a file write.
bool CropSelectedRegion(WindowState& state) noexcept
{
    if (IsRectEmpty(&state.selection) || (state.frameDelayMs && state.frameCount > 1))
        return false;
    DecodedImage cropped;
    if (FAILED(CopyImageRegion(state.image, state.selection, cropped)))
        return false;
    std::vector<std::uint8_t> opaque;
    if (FAILED(PrepareOpaqueBgra(cropped, opaque,
            ImageBackground(state.colors, state.fullScreen, state.frameDelayMs))))
        return false;
    state.image = std::move(cropped);
    state.opaque = std::move(opaque);
    state.selection = {};
    return true;
}

void CopySelectedRegion(HWND hwnd, const WindowState& state) noexcept
{
    DecodedImage cropped;
    const DecodedImage* image = &state.image;
    HRESULT hr = S_OK;
    if (!IsRectEmpty(&state.selection))
    {
        hr = CopyImageRegion(state.image, state.selection, cropped);
        image = &cropped;
    }
    if (SUCCEEDED(hr))
        hr = CopyImageToClipboard(hwnd, *image);
    if (FAILED(hr))
        MessageBoxW(hwnd, L"Could not copy image to clipboard.",
                    L"PictView", MB_OK | MB_ICONERROR);
}

bool PrepareDialogPath(std::wstring& path);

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
        if (!GetSaveFileNameW(&dialog) || !IsWindow(hwnd))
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
        if (!PrepareDialogPath(destination))
        {
            MessageBoxW(hwnd, L"The destination path is not supported.",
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

// The original renderer corrected non-square pixels on file sources by
// scaling the vertical display axis, leaving source coordinates intact.
UINT DisplayHeight(const WindowState& state) noexcept
{
    const auto& image = state.image;
    if (!state.hasFileSource || !image.height || !image.source.dpiX || !image.source.dpiY)
        return image.height;

    const auto corrected = static_cast<std::uint64_t>(image.height) *
                           image.source.dpiX / image.source.dpiY;
    constexpr std::uint64_t maxHeight = static_cast<std::uint64_t>(INT_MAX) *
                                        kZoomScale / kMaximumZoom;
    // Keep even the highest supported zoom representable in GDI.
    if (corrected > maxHeight)
        return image.height;
    return static_cast<UINT>((std::max)(std::uint64_t{1}, corrected));
}

// Calculate the scaled image in signed GDI pixel extents. Do not lose a
// one-pixel dimension when shrinking an unusually narrow image.
bool ImageExtent(const WindowState& state, int cw, int ch,
                 int& width, int& height) noexcept
{
    if (cw <= 0 || ch <= 0 || !state.image.width || !state.image.height)
        return false;
    const UINT displayHeight = DisplayHeight(state);
    if (state.layout == ZoomLayout::Fit)
    {
        RECT target{};
        if (!FitImage(state.image.width, displayHeight,
                      RECT{0, 0, cw, ch}, target, false))
            return false;
        width = target.right - target.left;
        height = target.bottom - target.top;
        return true;
    }

    std::uint64_t w = 0, h = 0;
    if (state.layout == ZoomLayout::Width)
    {
        w = (std::min)(static_cast<std::uint64_t>(cw),
                       static_cast<std::uint64_t>(state.image.width));
        h = (std::max)(std::uint64_t{1}, w * displayHeight / state.image.width);
    }
    else
    {
        w = (std::max)(std::uint64_t{1},
             static_cast<std::uint64_t>(state.image.width) * state.zoom / kZoomScale);
        h = (std::max)(std::uint64_t{1},
             static_cast<std::uint64_t>(displayHeight) * state.zoom / kZoomScale);
    }
    if (w > INT_MAX || h > INT_MAX)
        return false;
    width = static_cast<int>(w);
    height = static_cast<int>(h);
    return true;
}

int PreserveScroll(int oldPos, int oldExtent, int oldPage,
                   int extent, int page) noexcept
{
    const int limit = (std::max)(0, extent - page);
    std::int64_t pos = oldPos;
    if (oldExtent > 0 && oldPage > 0 && extent != oldExtent)
    {
        if (oldExtent <= oldPage)
            pos = limit / 2;
        else
            pos = (static_cast<std::int64_t>(oldPos) + oldPage / 2) *
                  extent / oldExtent - page / 2;
    }
    return static_cast<int>(std::clamp(pos, std::int64_t{0},
                                      static_cast<std::int64_t>(limit)));
}

// The host UI reserves a full-width status bar below the image viewport.
// Use real child scrollbars for that path so neither native window scroll
// bar extends across the status bar. Standalone callers keep the original
// root-window scrollbar contract.
bool HasChildScrollBars(const WindowState& state) noexcept
{
    return state.horizontalBar && state.verticalBar;
}

HWND ScrollWindowHandle(HWND owner, const WindowState& state, bool horizontal) noexcept
{
    return HasChildScrollBars(state) ? (horizontal ? state.horizontalBar : state.verticalBar) : owner;
}

int ScrollBarId(const WindowState& state, bool horizontal) noexcept
{
    return HasChildScrollBars(state) ? SB_CTL : (horizontal ? SB_HORZ : SB_VERT);
}

void SetViewerScrollInfo(HWND owner, const WindowState& state, bool horizontal,
                         SCROLLINFO& info) noexcept
{
    SetScrollInfo(ScrollWindowHandle(owner, state, horizontal), ScrollBarId(state, horizontal), &info, TRUE);
}

void InitializeStatusChrome(HWND owner, WindowState& state) noexcept
{
    if (!state.readInputPolicy)
        return;
    const auto policy = state.readInputPolicy();
    if (!policy.createStatusBar || !policy.updateStatusBar || !policy.releaseStatusBar)
        return;
    void* context = nullptr;
    HWND status = policy.createStatusBar(owner, &context);
    if (!status || !context)
    {
        if (context) policy.releaseStatusBar(context);
        return;
    }
    HWND h = CreateWindowExW(0, L"SCROLLBAR", nullptr, WS_CHILD | WS_CLIPSIBLINGS | SBS_HORZ,
                              0, 0, 0, 0, owner, nullptr, nullptr, nullptr);
    HWND v = CreateWindowExW(0, L"SCROLLBAR", nullptr, WS_CHILD | WS_CLIPSIBLINGS | SBS_VERT,
                              0, 0, 0, 0, owner, nullptr, nullptr, nullptr);
    if (!h || !v)
    {
        if (h) DestroyWindow(h);
        if (v) DestroyWindow(v);
        policy.releaseStatusBar(context);
        return;
    }
    state.statusBar = status;
    state.statusContext = context;
    state.releaseStatusBar = policy.releaseStatusBar;
    state.statusVisible = policy.statusBarVisible;
    state.horizontalBar = h;
    state.verticalBar = v;
    ShowScrollBar(owner, SB_BOTH, FALSE);
    // Only attach top chrome when child scrollbars are available, so the
    // vertical scroll track can be kept inside the actual image viewport.
    if (policy.createMenuBar && policy.layoutMenuBar && policy.releaseMenuBar)
    {
        void* menuContext = nullptr;
        HWND menu = policy.createMenuBar(owner, &menuContext);
        if (menu && menuContext)
        {
            state.menuBar = menu;
            state.menuContext = menuContext;
            state.releaseMenuBar = policy.releaseMenuBar;
        }
        else if (menuContext)
            policy.releaseMenuBar(menuContext);
    }
}

int LayoutStatusBar(WindowState& state, const RECT& client) noexcept
{
    if (!state.statusBar || !IsWindow(state.statusBar))
        return 0;
    if (!state.statusVisible || state.fullScreen)
    {
        ShowWindow(state.statusBar, SW_HIDE);
        return 0;
    }
    // Native status-bar WM_SIZE obtains the current font/DPI height.
    SendMessageW(state.statusBar, WM_SIZE, 0, 0);
    RECT status{};
    if (!GetWindowRect(state.statusBar, &status))
        return 0;
    const int height = static_cast<int>((std::max)(0L, status.bottom - status.top));
    if (!height || height >= client.bottom)
    {
        ShowWindow(state.statusBar, SW_HIDE);
        return 0;
    }
    if (!SetWindowPos(state.statusBar, nullptr, 0, client.bottom - height, client.right, height,
                      SWP_NOACTIVATE | SWP_NOZORDER | SWP_SHOWWINDOW))
    {
        ShowWindow(state.statusBar, SW_HIDE);
        return 0;
    }
    return height;
}

// Determine required bars from the scrollbar-free viewport. The guard
// prevents recursive WM_SIZE while controls or USER32 change the bars.
void UpdateLayout(HWND hwnd, WindowState& state) noexcept
{
    if (state.updatingLayout || IsIconic(hwnd))
        return;
    RECT client{};
    if (!GetClientRect(hwnd, &client) || client.right <= 0 || client.bottom <= 0)
        return;

    struct Guard
    {
        bool& active;
        explicit Guard(bool& value) noexcept : active(value) { active = true; }
        ~Guard() { active = false; }
    } guard(state.updatingLayout);

    const bool childBars = HasChildScrollBars(state);
    const int statusHeight = childBars ? LayoutStatusBar(state, client) : 0;
    int menuHeight = 0;
    if (state.menuContext && state.readInputPolicy)
    {
        const auto policy = state.readInputPolicy();
        if (policy.layoutMenuBar)
            menuHeight = std::clamp(policy.layoutMenuBar(state.menuContext, client.right,
                client.bottom - statusHeight, !state.fullScreen), 0,
                (std::max)(0, static_cast<int>(client.bottom) - statusHeight - 1));
    }
    const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    const UINT dpi = GetDpiForWindow(hwnd);
    const int barW = dpi ? GetSystemMetricsForDpi(SM_CXVSCROLL, dpi)
                         : GetSystemMetrics(SM_CXVSCROLL);
    const int barH = dpi ? GetSystemMetricsForDpi(SM_CYHSCROLL, dpi)
                         : GetSystemMetrics(SM_CYHSCROLL);
    const std::int64_t baseW64 = static_cast<std::int64_t>(client.right) +
                                 ((!childBars && (style & WS_VSCROLL)) ? barW : 0);
    const std::int64_t baseH64 = static_cast<std::int64_t>(client.bottom) - statusHeight - menuHeight +
                                 ((!childBars && (style & WS_HSCROLL)) ? barH : 0);
    if (baseW64 <= 0 || baseH64 <= 0 || baseW64 > INT_MAX || baseH64 > INT_MAX)
        return;
    const int baseW = static_cast<int>(baseW64);
    const int baseH = static_cast<int>(baseH64);

    int w = 0, h = 0;
    if (!ImageExtent(state, baseW, baseH, w, h))
        return;
    bool horizontal = false, vertical = false;
    if (state.layout == ZoomLayout::Percent)
    {
        // Each added bar can require the other; the requirements are
        // monotonic because the manually scaled image size does not change.
        for (int i = 0; i < 2; ++i)
        {
            horizontal = horizontal || w > (std::max)(1, baseW - (vertical ? barW : 0));
            vertical = vertical || h > (std::max)(1, baseH - (horizontal ? barH : 0));
        }
    }
    else if (state.layout == ZoomLayout::Width && h > baseH)
    {
        // Avoid oscillation at the shrink-to-width scrollbar boundary.
        // If reducing the available width would fit the whole image, use
        // the height-limited fit without a scrollbar instead.
        int reducedW = 0, reducedH = 0;
        vertical = ImageExtent(state, (std::max)(1, baseW - barW),
                               baseH, reducedW, reducedH) && reducedH > baseH;
    }

    if (childBars)
    {
        // A minimized or extremely small viewport cannot accommodate a
        // scroll control; keep at least one pixel of drawable image area.
        horizontal = horizontal && baseH > barH;
        vertical = vertical && baseW > barW;
        client.right = baseW - (vertical ? barW : 0);
        client.bottom = baseH - (horizontal ? barH : 0);
        if (horizontal)
            SetWindowPos(state.horizontalBar, nullptr, 0, menuHeight + client.bottom, client.right, barH,
                         SWP_NOACTIVATE | SWP_NOZORDER | SWP_SHOWWINDOW);
        else
            ShowWindow(state.horizontalBar, SW_HIDE);
        if (vertical)
            SetWindowPos(state.verticalBar, nullptr, client.right, menuHeight, barW, client.bottom,
                         SWP_NOACTIVATE | SWP_NOZORDER | SWP_SHOWWINDOW);
        else
            ShowWindow(state.verticalBar, SW_HIDE);
    }
    else
    {
        if (((style & WS_HSCROLL) != 0) != horizontal)
            ShowScrollBar(hwnd, SB_HORZ, horizontal);
        if (((style & WS_VSCROLL) != 0) != vertical)
            ShowScrollBar(hwnd, SB_VERT, vertical);
        if (!GetClientRect(hwnd, &client))
            return;
    }
    if (client.right <= 0 || client.bottom <= 0 ||
        !ImageExtent(state, client.right, client.bottom, w, h))
        return;
    if (state.layout == ZoomLayout::Width && !vertical && h > client.bottom)
    {
        RECT target{};
        if (!FitImage(state.image.width, DisplayHeight(state), client, target, false))
            return;
        w = target.right - target.left;
        h = target.bottom - target.top;
    }

    state.scrollX = horizontal ? PreserveScroll(state.scrollX, state.drawWidth,
                       state.pageWidth, w, client.right) : 0;
    state.scrollY = vertical ? PreserveScroll(state.scrollY, state.drawHeight,
                       state.pageHeight, h, client.bottom) : 0;
    state.drawWidth = w;
    state.drawHeight = h;
    state.pageWidth = client.right;
    state.pageHeight = client.bottom;
    state.viewportTop = menuHeight;

    SCROLLINFO info{};
    info.cbSize = sizeof(info);
    info.fMask = SIF_RANGE | SIF_PAGE | SIF_POS | SIF_DISABLENOSCROLL;
    if (horizontal)
    {
        info.nMax = w - 1;
        info.nPage = static_cast<UINT>(client.right);
        info.nPos = state.scrollX;
        SetViewerScrollInfo(hwnd, state, true, info);
    }
    if (vertical)
    {
        info.nMax = h - 1;
        info.nPage = static_cast<UINT>(client.bottom);
        info.nPos = state.scrollY;
        SetViewerScrollInfo(hwnd, state, false, info);
    }
}

void RefreshLayout(HWND hwnd, WindowState& state) noexcept
{
    UpdateLayout(hwnd, state);
    if (!state.updatingLayout)
        RefreshTitle(hwnd, state);
    InvalidateRect(hwnd, nullptr, FALSE);
}

// Derive the legacy zoom lattice from powers of two and the historical
// 1259/1000 approximation of the cube root of two. Use fixed point so
// crossing 100%, 200%, ... does not accumulate floating-point drift.
int ZoomAtStep(int step) noexcept
{
    std::int64_t factor = kZoomScale;
    if (step > 0)
    {
        for (; step >= 3; step -= 3)
            factor *= 2;
        for (; step > 0; --step)
            factor = factor * kZoomStep / 1000;
    }
    else
    {
        for (; step <= -3; step += 3)
            factor /= 2;
        for (; step < 0; ++step)
            factor = factor * 1000 / kZoomStep;
    }
    return static_cast<int>(std::clamp(factor,
        static_cast<std::int64_t>(kMinimumZoom), static_cast<std::int64_t>(kMaximumZoom)));
}

void StepZoom(HWND hwnd, WindowState& state, bool increase) noexcept
{
    if (!state.image.width)
        return;
    const int current = state.layout == ZoomLayout::Percent ? state.zoom :
        static_cast<int>((std::max)(std::int64_t{1},
            static_cast<std::int64_t>(state.drawWidth) * kZoomScale / state.image.width));

    // The historical lower bound is reached after eleven negative octaves;
    // the upper bound is sixteen times the source size (four octaves).
    constexpr int first = -33, last = 12;
    const int start = increase ? first : last;
    const int end = increase ? last : first;
    const int direction = increase ? 1 : -1;
    for (int step = start; ; step += direction)
    {
        const int candidate = ZoomAtStep(step);
        if ((increase ? candidate > current : candidate < current) &&
            (candidate < kZoomScale / 4 ||
             candidate / (kZoomScale / 100) != current / (kZoomScale / 100)))
        {
            state.layout = ZoomLayout::Percent;
            state.zoom = candidate;
            RefreshLayout(hwnd, state);
            return;
        }
        if (step == end)
            return;
    }
}

// Set a full-width position without routing it through the 16-bit scroll
// message payload. Both scrollbar and hand-tool movement use this contract.
void SetImageScroll(HWND hwnd, WindowState& state, bool horizontal,
                    std::int64_t next) noexcept
{
    const int extent = horizontal ? state.drawWidth : state.drawHeight;
    const int page = horizontal ? state.pageWidth : state.pageHeight;
    int& position = horizontal ? state.scrollX : state.scrollY;
    if (page <= 0 || extent <= page)
        return;
    const int clamped = static_cast<int>(std::clamp(next, std::int64_t{0},
        static_cast<std::int64_t>(extent - page)));
    if (clamped == position)
        return;
    position = clamped;
    SCROLLINFO info{};
    info.cbSize = sizeof(info);
    info.fMask = SIF_POS;
    info.nPos = position;
    SetViewerScrollInfo(hwnd, state, horizontal, info);
    InvalidateRect(hwnd, nullptr, FALSE);
}

// Match the legacy hand tool: a modifier click centers the clicked source
// position at the next zoom level; an ordinary drag pans by pixel deltas.
void ZoomAtPoint(HWND hwnd, WindowState& state, POINT point, bool increase) noexcept
{
    const int oldWidth = state.drawWidth, oldHeight = state.drawHeight;
    if (oldWidth <= 0 || oldHeight <= 0)
        return;
    const auto sourceOffset = [](int coordinate, int extent, int page, int scroll)
    {
        const int origin = extent <= page ? (page - extent) / 2 : -scroll;
        return std::clamp(static_cast<std::int64_t>(coordinate) - origin,
                          std::int64_t{0}, static_cast<std::int64_t>(extent - 1));
    };
    const auto x = sourceOffset(point.x, oldWidth, state.pageWidth, state.scrollX);
    const auto y = sourceOffset(point.y - state.viewportTop, oldHeight, state.pageHeight, state.scrollY);
    const auto oldLayout = state.layout;
    const int oldZoom = state.zoom;
    StepZoom(hwnd, state, increase);
    if (state.layout == oldLayout && state.zoom == oldZoom)
        return;
    SetImageScroll(hwnd, state, true,
        x * state.drawWidth / oldWidth - state.pageWidth / 2);
    SetImageScroll(hwnd, state, false,
        y * state.drawHeight / oldHeight - state.pageHeight / 2);
}

// Map client coordinates into original pixels, with an explicit clamping
// mode for captured drags that extend beyond the visible image.
bool ImagePoint(const WindowState& state, POINT client, POINT& source,
                bool clampOutside) noexcept
{
    if (state.drawWidth <= 0 || state.drawHeight <= 0 ||
        !state.image.width || !state.image.height)
        return false;
    const int originX = state.drawWidth <= state.pageWidth
        ? (state.pageWidth - state.drawWidth) / 2 : -state.scrollX;
    const int originY = state.drawHeight <= state.pageHeight
        ? (state.pageHeight - state.drawHeight) / 2 : -state.scrollY;
    auto x = static_cast<std::int64_t>(client.x) - originX;
    const auto viewportY = static_cast<std::int64_t>(client.y) - state.viewportTop;
    auto y = viewportY - originY;
    if (!clampOutside && (client.x < 0 || viewportY < 0 || client.x >= state.pageWidth ||
                          viewportY >= state.pageHeight || x < 0 || y < 0 ||
                          x >= state.drawWidth || y >= state.drawHeight))
        return false;
    // Captured drags beyond the image must reach its true last source
    // pixel even when one displayed pixel represents many source pixels.
    const auto map = [](std::int64_t coordinate, int extent, UINT pixels)
    {
        if (coordinate < 0)
            return LONG{0};
        if (coordinate >= extent)
            return static_cast<LONG>(pixels - 1);
        return static_cast<LONG>(coordinate * pixels / extent);
    };
    source = {map(x, state.drawWidth, state.image.width),
              map(y, state.drawHeight, state.image.height)};
    return true;
}

RECT WorkingRegion(const WindowState& state) noexcept
{
    if (!state.regionDragging || !state.regionMoved)
        return {};
    return {(std::min)(state.regionAnchor.x, state.regionCursor.x),
            (std::min)(state.regionAnchor.y, state.regionCursor.y),
            (std::max)(state.regionAnchor.x, state.regionCursor.x) + 1,
            (std::max)(state.regionAnchor.y, state.regionCursor.y) + 1};
}

// Use the original four status fields. Source coordinates and RGB are
// derived from the exact unscaled BGRA frame, never from display pixels.
void UpdateStatusBar(HWND hwnd, WindowState& state, bool mouseLeft = false) noexcept
{
    if (!state.statusContext || !state.statusVisible || state.fullScreen || !state.readInputPolicy)
        return;
    const auto policy = state.readInputPolicy();
    if (!policy.updateStatusBar)
        return;
    NativeViewerStatus status;
    switch (state.tool)
    {
    case ViewerTool::Hand: status.tool = NativeViewerStatusTool::Hand; break;
    case ViewerTool::Select: status.tool = NativeViewerStatusTool::Select; break;
    case ViewerTool::Zoom: status.tool = NativeViewerStatusTool::Zoom; break;
    case ViewerTool::Pipette: status.tool = NativeViewerStatusTool::Pipette; break;
    }
    status.imageWidth = status.width = state.image.width;
    status.imageHeight = status.height = state.image.height;
    const RECT working = WorkingRegion(state);
    const RECT region = !IsRectEmpty(&working) ? working : state.selection;
    if (!IsRectEmpty(&region))
    {
        status.width = static_cast<UINT>(region.right - region.left);
        status.height = static_cast<UINT>(region.bottom - region.top);
    }
    if (!IsRectEmpty(&working))
    {
        status.anchorValid = true;
        status.anchor = {working.left, working.top};
    }
    POINT screen{}, point{};
    if (!mouseLeft && !state.fileDialogActive && IsWindowEnabled(hwnd) &&
        GetCursorPos(&screen) && WindowFromPoint(screen) == hwnd)
    {
        point = screen;
        if (ScreenToClient(hwnd, &point) && ImagePoint(state, point, status.cursor, false))
        {
            const auto column = static_cast<std::uint64_t>(status.cursor.x) * 4;
            const auto offset = static_cast<std::uint64_t>(status.cursor.y) * state.image.stride + column;
            if (column + 4 <= state.image.stride && offset <= state.image.bgra.size() &&
                state.image.bgra.size() - static_cast<std::size_t>(offset) >= 4)
            {
                const auto* pixel = state.image.bgra.data() + static_cast<std::size_t>(offset);
                status.cursorValid = true;
                status.color = RGB(pixel[2], pixel[1], pixel[0]);
            }
        }
    }
    policy.updateStatusBar(state.statusContext, status);
}

// The existing tooltip class paints a borrowed, NUL-terminated ANSI buffer.
// Keep that storage in the viewer state until its owned popup is destroyed.
void HidePipette(WindowState& state) noexcept
{
    if (state.pipetteWindow && IsWindow(state.pipetteWindow))
        ShowWindow(state.pipetteWindow, SW_HIDE);
}

void ClosePipette(WindowState& state) noexcept
{
    if (state.pipetteWindow && IsWindow(state.pipetteWindow))
        DestroyWindow(state.pipetteWindow);
    state.pipetteWindow = nullptr;
    state.pipetteText[0] = '\0';
}

void UpdatePipette(HWND hwnd, WindowState& state) noexcept
{
    if (state.tool != ViewerTool::Pipette || !state.readInputPolicy ||
        state.fileDialogActive || !IsWindowEnabled(hwnd) ||
        GetActiveWindow() != hwnd)
    {
        HidePipette(state);
        return;
    }
    const auto policy = state.readInputPolicy();
    POINT screen{}, client{}, source{};
    RECT viewport{};
    if (!policy.resourceModule || !policy.pipetteClass || !policy.formatPipette ||
        !GetCursorPos(&screen) || WindowFromPoint(screen) != hwnd ||
        !GetClientRect(hwnd, &viewport))
    {
        HidePipette(state);
        return;
    }
    client = screen;
    if (!ScreenToClient(hwnd, &client) || !PtInRect(&viewport, client))
    {
        HidePipette(state);
        return;
    }

    const bool inImage = ImagePoint(state, client, source, false);
    COLORREF color = WorkspaceColor(state.colors, state.fullScreen);
    if (inImage)
    {
        // Sample the original decoded pixel, not the scaled/composited
        // display or a cage overlay. Check the row and backing storage.
        const auto column = static_cast<std::uint64_t>(source.x) * 4;
        const auto offset = static_cast<std::uint64_t>(source.y) *
                            state.image.stride + column;
        if (column + 4 > state.image.stride || offset > state.image.bgra.size() ||
            state.image.bgra.size() - static_cast<std::size_t>(offset) < 4)
        {
            HidePipette(state);
            return;
        }
        const auto* pixel = state.image.bgra.data() + static_cast<std::size_t>(offset);
        color = RGB(pixel[2], pixel[1], pixel[0]);
    }

    char next[sizeof(state.pipetteText)]{};
    if (!policy.formatPipette(policy.pipetteHex, inImage, source.x, source.y,
                              color, next, sizeof(next)))
    {
        HidePipette(state);
        return;
    }
    HDC dc = GetDC(hwnd);
    if (!dc)
    {
        HidePipette(state);
        return;
    }
    const auto oldFont = SelectObject(dc, GetStockObject(ANSI_VAR_FONT));
    SIZE size{};
    const BOOL measured = GetTextExtentPoint32A(dc, next, lstrlenA(next), &size);
    if (oldFont && oldFont != HGDI_ERROR)
        SelectObject(dc, oldFont);
    ReleaseDC(hwnd, dc);
    if (!measured)
    {
        HidePipette(state);
        return;
    }

    TRACKMOUSEEVENT tracking{};
    tracking.cbSize = sizeof(tracking);
    tracking.dwFlags = TME_LEAVE;
    tracking.hwndTrack = hwnd;
    if (!TrackMouseEvent(&tracking))
    {
        HidePipette(state);
        return;
    }
    if (!state.pipetteWindow || !IsWindow(state.pipetteWindow))
    {
        state.pipetteWindow = CreateWindowExA(WS_EX_NOACTIVATE, policy.pipetteClass,
            "", WS_POPUP, screen.x + 2, screen.y + 2, size.cx + 7, size.cy + 3,
            hwnd, nullptr, policy.resourceModule, state.pipetteText);
        if (!state.pipetteWindow)
            return;
    }
    const bool changed = std::strcmp(next, state.pipetteText) != 0;
    if (changed)
        std::memcpy(state.pipetteText, next, sizeof(next));
    RECT old{};
    const RECT desired{screen.x + 2, screen.y + 2,
                       screen.x + size.cx + 9, screen.y + size.cy + 5};
    if (!IsWindowVisible(state.pipetteWindow) ||
        !GetWindowRect(state.pipetteWindow, &old) || !EqualRect(&old, &desired))
    {
        if (!SetWindowPos(state.pipetteWindow, nullptr, desired.left, desired.top,
                          size.cx + 7, size.cy + 3,
                          SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW))
        {
            HidePipette(state);
            return;
        }
    }
    if (changed)
        InvalidateRect(state.pipetteWindow, nullptr, FALSE);
}

// The original plugin supplies its tool and modifier cursors.
// Standalone callers and missing resource modules have a system fallback.
void RefreshViewerCursor(HWND hwnd, const WindowState& state) noexcept
{
    const bool control = GetKeyState(VK_CONTROL) < 0;
    const bool shift = GetKeyState(VK_SHIFT) < 0;
    const bool alt = GetKeyState(VK_MENU) < 0;
    HCURSOR cursor = nullptr;
    POINT client{}, source{};
    const bool inImage = state.regionDragging ||
        (GetCursorPos(&client) && ScreenToClient(hwnd, &client) &&
         ImagePoint(state, client, source, false));
    if (state.readInputPolicy)
    {
        const auto policy = state.readInputPolicy();
        UINT id = 0;
        switch (state.tool)
        {
        case ViewerTool::Hand:
            id = state.draggingImage ? policy.dragCursor :
                !alt && control != shift ? (control ? policy.zoomInCursor : policy.zoomOutCursor) :
                policy.handCursor;
            break;
        case ViewerTool::Select:
            id = inImage ? policy.selectionCursor : 0;
            break;
        case ViewerTool::Zoom:
            id = shift && !control && !alt && !state.regionDragging
                ? policy.zoomOutCursor : policy.zoomInCursor;
            break;
        case ViewerTool::Pipette:
            id = !alt && control != shift ? (control ? policy.zoomInCursor : policy.zoomOutCursor) :
                 policy.pipetteCursor;
            break;
        }
        if (policy.resourceModule && id)
            cursor = LoadCursorW(policy.resourceModule, MAKEINTRESOURCEW(id));
    }
    if (!cursor)
    {
        if (state.tool == ViewerTool::Zoom || state.tool == ViewerTool::Pipette ||
            (state.tool == ViewerTool::Select && inImage))
            cursor = LoadCursor(nullptr, IDC_CROSS);
        else if (state.tool == ViewerTool::Hand &&
                 (state.draggingImage || state.drawWidth > state.pageWidth ||
                  state.drawHeight > state.pageHeight))
            cursor = LoadCursor(nullptr, IDC_HAND);
        else
            cursor = LoadCursor(nullptr, IDC_ARROW);
    }
    SetCursor(cursor);
}

void RefreshViewerCursorUnderMouse(HWND hwnd, const WindowState& state) noexcept
{
    POINT point{};
    RECT client{};
    if (state.draggingImage || state.regionDragging ||
        (GetCursorPos(&point) && WindowFromPoint(point) == hwnd &&
         ScreenToClient(hwnd, &point) && GetClientRect(hwnd, &client) &&
         PtInRect(&client, point)))
        RefreshViewerCursor(hwnd, state);
}

void EndImageDrag(HWND hwnd, WindowState& state) noexcept
{
    state.draggingImage = false;
    if (GetCapture() == hwnd)
        ReleaseCapture();
    RefreshViewerCursorUnderMouse(hwnd, state);
}

void ScrollImage(HWND hwnd, WindowState& state, bool horizontal, UINT command) noexcept
{
    const int extent = horizontal ? state.drawWidth : state.drawHeight;
    const int page = horizontal ? state.pageWidth : state.pageHeight;
    int& position = horizontal ? state.scrollX : state.scrollY;
    if (page <= 0 || extent <= page)
        return;
    const int limit = extent - page;
    const int bar = ScrollBarId(state, horizontal);
    std::int64_t next = position;
    switch (command)
    {
    case SB_LINEUP: next -= 16; break;
    case SB_LINEDOWN: next += 16; break;
    case SB_PAGEUP: next -= page; break;
    case SB_PAGEDOWN: next += page; break;
    case SB_TOP: next = 0; break;
    case SB_BOTTOM: next = limit; break;
    case SB_THUMBTRACK:
    {
        // HIWORD(wParam) truncates large scrollbar positions to 16 bits.
        // SIF_TRACKPOS is defined during SB_THUMBTRACK, not after release.
        SCROLLINFO info{};
        info.cbSize = sizeof(info);
        info.fMask = SIF_TRACKPOS;
        if (!GetScrollInfo(ScrollWindowHandle(hwnd, state, horizontal), bar, &info))
            return;
        next = info.nTrackPos;
        break;
    }
    case SB_THUMBPOSITION:
        // Every track message already commits the 32-bit position.
        return;
    default: return;
    }
    SetImageScroll(hwnd, state, horizontal, next);
}

// Stop a region operation without committing an unfinished selection.
// Capture can already belong to another window (WM_CAPTURECHANGED).
void CancelRegionDrag(HWND hwnd, WindowState& state, bool releaseCapture = true) noexcept
{
    if (!state.regionDragging)
        return;
    state.regionDragging = false;
    state.regionMoved = false;
    if (state.regionTimer)
    {
        KillTimer(hwnd, state.regionTimer);
        state.regionTimer = 0;
    }
    if (releaseCapture && GetCapture() == hwnd)
        ReleaseCapture();
    InvalidateRect(hwnd, nullptr, FALSE);
    RefreshViewerCursorUnderMouse(hwnd, state);
}

void SetViewerTool(HWND hwnd, WindowState& state, ViewerTool tool) noexcept
{
    if (state.regionDragging)
        CancelRegionDrag(hwnd, state);
    if (state.draggingImage)
        EndImageDrag(hwnd, state);
    if (tool != ViewerTool::Pipette)
        ClosePipette(state);
    state.tool = tool;
    RefreshViewerCursorUnderMouse(hwnd, state);
    if (tool == ViewerTool::Pipette)
        UpdatePipette(hwnd, state);
    UpdateStatusBar(hwnd, state);
    InvalidateRect(hwnd, nullptr, FALSE); // also publish the changed toolbar tool
}

void StartRegionDrag(HWND hwnd, WindowState& state, POINT point) noexcept
{
    if (state.regionDragging)
        return;
    POINT source{};
    if (!ImagePoint(state, point, source, true))
        return;
    if (state.tool == ViewerTool::Select)
        state.selection = {};
    state.regionPress = point;
    state.regionAnchor = state.regionCursor = state.regionLast = source;
    state.regionMoved = false;
    SetCapture(hwnd);
    state.regionDragging = GetCapture() == hwnd;
    if (state.regionDragging)
    {
        // Share the monotonic timer ID sequence with animation, so queued
        // messages from a cancelled drag cannot affect a new drag.
        if (++state.nextTimerId == 0)
            ++state.nextTimerId;
        state.regionTimer = SetTimer(hwnd, state.nextTimerId, 25, nullptr);
    }
    InvalidateRect(hwnd, nullptr, FALSE);
}

void UpdateRegionDrag(HWND hwnd, WindowState& state, POINT point, bool shift, bool move) noexcept
{
    POINT source{};
    if (!state.regionDragging || !ImagePoint(state, point, source, true))
        return;
    const RECT previous = WorkingRegion(state);
    if (!state.regionMoved)
    {
        const auto dx = static_cast<std::int64_t>(point.x) - state.regionPress.x;
        const auto dy = static_cast<std::int64_t>(point.y) - state.regionPress.y;
        const int dragX = GetSystemMetrics(SM_CXDRAG), dragY = GetSystemMetrics(SM_CYDRAG);
        if (dx >= -dragX && dx <= dragX && dy >= -dragY && dy <= dragY)
            return;
        state.regionMoved = true;
    }

    const LONG maxX = static_cast<LONG>(state.image.width - 1);
    const LONG maxY = static_cast<LONG>(state.image.height - 1);
    if (move)
    {
        // SPACE moves the whole working cage without changing its size.
        const LONG dx = std::clamp(source.x - state.regionLast.x,
            -(std::min)(state.regionAnchor.x, state.regionCursor.x),
            maxX - (std::max)(state.regionAnchor.x, state.regionCursor.x));
        const LONG dy = std::clamp(source.y - state.regionLast.y,
            -(std::min)(state.regionAnchor.y, state.regionCursor.y),
            maxY - (std::max)(state.regionAnchor.y, state.regionCursor.y));
        state.regionAnchor.x += dx;
        state.regionAnchor.y += dy;
        state.regionCursor.x += dx;
        state.regionCursor.y += dy;
    }
    else
    {
        state.regionCursor = source;
        if (shift && state.tool == ViewerTool::Select)
        {
            const LONG dx = source.x - state.regionAnchor.x;
            const LONG dy = source.y - state.regionAnchor.y;
            const LONG ax = dx < 0 ? -dx : dx;
            const LONG ay = dy < 0 ? -dy : dy;
            const LONG limitX = dx < 0 ? state.regionAnchor.x : maxX - state.regionAnchor.x;
            const LONG limitY = dy < 0 ? state.regionAnchor.y : maxY - state.regionAnchor.y;
            const LONG size = (std::min)((std::max)(ax, ay), (std::min)(limitX, limitY));
            state.regionCursor = {state.regionAnchor.x + (dx < 0 ? -size : size),
                                  state.regionAnchor.y + (dy < 0 ? -size : size)};
        }
    }
    state.regionLast = source;
    const RECT current = WorkingRegion(state);
    if (!EqualRect(&previous, &current))
        InvalidateRect(hwnd, nullptr, FALSE);
}

void FinishRegionDrag(HWND hwnd, WindowState& state, POINT point) noexcept
{
    if (!state.regionDragging)
        return;
    UpdateRegionDrag(hwnd, state, point, GetKeyState(VK_SHIFT) < 0, GetKeyState(VK_SPACE) < 0);
    const RECT region = WorkingRegion(state);
    CancelRegionDrag(hwnd, state);
    if (state.tool == ViewerTool::Select)
    {
        state.selection = region;
        InvalidateRect(hwnd, nullptr, FALSE);
        return;
    }
    if (IsRectEmpty(&region))
    {
        ZoomAtPoint(hwnd, state, point, true);
        return;
    }
    if (state.pageWidth <= 0 || state.pageHeight <= 0)
        return;

    // Fit the selected region in display units, then center the original
    // pixels in the actual post-scrollbar viewport.
    const auto regionHeight = (std::max)(std::int64_t{1},
        static_cast<std::int64_t>(region.bottom - region.top) * DisplayHeight(state) /
        state.image.height);
    const std::int64_t zoomX = static_cast<std::int64_t>(state.pageWidth) * kZoomScale /
                               (region.right - region.left);
    const std::int64_t zoomY = static_cast<std::int64_t>(state.pageHeight) * kZoomScale /
                               regionHeight;
    state.layout = ZoomLayout::Percent;
    state.zoom = static_cast<int>(std::clamp((std::min)(zoomX, zoomY),
        static_cast<std::int64_t>(kMinimumZoom), static_cast<std::int64_t>(kMaximumZoom)));
    RefreshLayout(hwnd, state);
    const std::int64_t centerX = static_cast<std::int64_t>(region.left) + region.right;
    const std::int64_t centerY = static_cast<std::int64_t>(region.top) + region.bottom;
    SetImageScroll(hwnd, state, true,
        centerX * state.drawWidth / (2LL * state.image.width) - state.pageWidth / 2);
    SetImageScroll(hwnd, state, false,
        centerY * state.drawHeight / (2LL * state.image.height) - state.pageHeight / 2);
}

// Refresh only at explicit interaction boundaries, never in Paint. Older
// hosts retain their previous optimistic command availability.
void RefreshSourceSelection(WindowState& state) noexcept
{
    state.sourceSelectionKnown = false;
    state.sourceSelected = false;
    state.navigationProbed = state.viewerReady;
    state.sourceAvailable = true;
    state.previousFile = state.nextFile = true;
    state.previousSelected = state.nextSelected = true;
    auto& navigation = state.navigation;
    if (!state.viewerReady || !state.hasFileSource ||
        navigation.sourceUID < 0 || navigation.index < 0)
        return;

    if (navigation.probe)
    {
        using Result = SalamanderSdk::UnicodeViewerProbeResult;
        const auto probe = [&](BOOL previous, BOOL selected, bool& enabled)
        {
            const auto result = navigation.probe(navigation.context,
                navigation.sourceUID, navigation.index, state.path.c_str(),
                previous, selected);
            if (result == Result::Unavailable)
                state.sourceAvailable = false;
            enabled = result == Result::Found || result == Result::Busy;
            // Do not wait on three more serialized source requests when
            // the first one timed out. Unknown commands remain retryable.
            return result == Result::Found || result == Result::End;
        };
        if (!probe(TRUE, FALSE, state.previousFile) ||
            !probe(FALSE, FALSE, state.nextFile) ||
            !probe(TRUE, TRUE, state.previousSelected) ||
            !probe(FALSE, TRUE, state.nextSelected))
            return;
    }

    if (navigation.querySelection)
    {
        BOOL selected = FALSE;
        if (navigation.querySelection(navigation.context, navigation.sourceUID,
                                      &navigation.index, state.path.c_str(), &selected))
        {
            state.sourceSelectionKnown = true;
            state.sourceSelected = selected != FALSE;
        }
    }
}

// The candidate is complete before replacing displayed pixels. Reload keeps
// the old cache lock; switching files releases it only after the old
// decoder has been disposed of.
void CommitSource(HWND hwnd, WindowState& state, WindowState& candidate,
                  bool changedFile) noexcept
{
    StopAnimation(hwnd, state);
    state.gif.Swap(candidate.gif);
    candidate.gif.Reset();
    if (changedFile && state.closedEvent && SetEvent(state.closedEvent))
        state.closedEvent = nullptr;
    state.path = std::move(candidate.path);
    state.hasFileSource = true;
    state.image = std::move(candidate.image);
    state.opaque = std::move(candidate.opaque);
    state.selection = {};
    state.frame = candidate.frame;
    state.frameCount = candidate.frameCount;
    state.frameDelayMs = candidate.frameDelayMs;
    state.animationPlaying = candidate.animationPlaying;
    state.scrollX = state.scrollY = 0;
    state.drawWidth = state.drawHeight = 0;
    RefreshSourceSelection(state);
    RefreshTitle(hwnd, state);
    RefreshLayout(hwnd, state);
    ArmAnimation(hwnd, state);
}

// Use the original localized pipe-separated filter when available. Convert
// the resource to the double-NUL list required by GetOpenFileNameW.
std::wstring OpenImageFilter(const WindowState& state)
{
    if (state.readInputPolicy)
    {
        const auto policy = state.readInputPolicy();
        LPWSTR resource = nullptr;
        const int length = policy.languageModule && policy.openFilter
            ? LoadStringW(policy.languageModule, policy.openFilter,
                          reinterpret_cast<LPWSTR>(&resource), 0) : 0;
        if (length > 0 && resource)
        {
            std::wstring filter(resource, static_cast<std::size_t>(length));
            std::replace(filter.begin(), filter.end(), L'|', L'\0');
            // A resource may already end with a separator or two.
            filter.push_back(L'\0');
            filter.push_back(L'\0');
            return filter;
        }
    }
    static constexpr wchar_t fallback[] =
        L"All files (*.*)\0*.*\0";
    return std::wstring(fallback, sizeof(fallback) / sizeof(fallback[0]));
}

// The common dialog returns an absolute filesystem path. Only add the
// extended prefix for a long drive/UNC path; do not resolve or shorten names.
bool PrepareDialogPath(std::wstring& path)
{
    if (path.empty() || path.size() >= 32767)
        return false;
    if (path.compare(0, 4, L"\\\\?\\") == 0)
        return true;
    if (path.compare(0, 4, L"\\\\.\\") == 0)
        return false;
    if (path.size() < MAX_PATH)
        return true;
    if (path.compare(0, 2, L"\\\\") == 0)
        path = L"\\\\?\\UNC\\" + path.substr(2);
    else if (path.size() >= 3 && path[1] == L':' && path[2] == L'\\')
        path.insert(0, L"\\\\?\\");
    else
        return false;
    return path.size() < 32767;
}

// File/Open keeps the current source, decoded frame and navigation on
// cancellation or decode failure. A successful independent open disconnects
// panel navigation. Conservatively keep an existing host cache lock until
// close: the selected name might be another spelling of that same file.
void OpenSource(HWND hwnd, WindowState& state) noexcept
{
    if (state.fileDialogActive)
        return;
    state.fileDialogActive = true;
    HidePipette(state);
    if (state.draggingImage)
        EndImageDrag(hwnd, state);
    DisarmAnimation(hwnd, state);
    struct Restore
    {
        HWND hwnd;
        WindowState& state;
        ~Restore()
        {
            state.fileDialogActive = false;
            if (IsWindow(hwnd) && !state.animationTimer)
                ArmAnimation(hwnd, state);
        }
    } restore{hwnd, state};
    try
    {
        std::vector<wchar_t> path(32768, L'\0');
        const auto filter = OpenImageFilter(state);
        OPENFILENAMEW dialog{};
        dialog.lStructSize = sizeof(dialog);
        dialog.hwndOwner = hwnd;
        dialog.lpstrFilter = filter.c_str();
        dialog.nFilterIndex = 1;
        dialog.lpstrFile = path.data();
        dialog.nMaxFile = static_cast<DWORD>(path.size());
        dialog.Flags = OFN_EXPLORER | OFN_HIDEREADONLY | OFN_PATHMUSTEXIST |
                       OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
        if (!GetOpenFileNameW(&dialog))
        {
            if (CommDlgExtendedError() && IsWindow(hwnd))
                MessageBoxW(hwnd, L"Could not open the file selection dialog.",
                            L"PictView", MB_OK | MB_ICONERROR);
            return;
        }
        if (!IsWindow(hwnd))
            return;
        WindowState candidate;
        candidate.path.assign(path.data());
        candidate.autoRotate = state.autoRotate;
        candidate.colors = state.colors;
        candidate.fullScreen = state.fullScreen;
        if (PrepareDialogPath(candidate.path) && LoadSource(candidate))
        {
            state.navigation.sourceUID = -1;
            state.navigation.index = -1;
            if (state.readInputPolicy)
            {
                const auto zoom = state.readInputPolicy().configuredZoom;
                state.layout = zoom == NativeViewerZoom::ShrinkToWidth ? ZoomLayout::Width :
                               zoom == NativeViewerZoom::Original ? ZoomLayout::Percent :
                               ZoomLayout::Fit;
                state.zoom = kZoomScale;
            }
            CommitSource(hwnd, state, candidate, false);
            return;
        }
    }
    catch (...)
    {
        // Preserve the previously displayed source.
    }
    if (IsWindow(hwnd))
        MessageBoxW(hwnd, L"Could not open the selected image.",
                    L"PictView", MB_OK | MB_ICONERROR);
}

void ReloadSource(HWND hwnd, WindowState& state) noexcept
{
    if (!state.hasFileSource)
        return;
    try
    {
        WindowState candidate;
        candidate.path = state.path;
        candidate.autoRotate = state.autoRotate;
        candidate.colors = state.colors;
        candidate.fullScreen = state.fullScreen;
        if (LoadSource(candidate))
        {
            CommitSource(hwnd, state, candidate, false);
            return;
        }
    }
    catch (...)
    {
        // Preserve the currently displayed image on failure.
    }
    MessageBoxW(hwnd, L"Could not reload the image.", L"PictView", MB_OK | MB_ICONERROR);
}

// Resolve the next exact file from the host, then decode into an independent
// candidate. A failed decode never replaces the visible frame or its source.
void NavigateImage(HWND hwnd, WindowState& state, bool previous,
                   bool endpoint, bool onlySelected) noexcept
{
    auto& navigation = state.navigation;
    if (!navigation.navigate || navigation.sourceUID < 0)
        return;
    try
    {
        std::wstring current = state.path;
        std::wstring buffer(SalamanderSdk::UnicodeViewerPathCapacity, L'\0');
        int index = endpoint ? -1 : navigation.index;
        bool first = true;
        for (;;)
        {
            const int oldIndex = index;
            if (!navigation.navigate(navigation.context, navigation.sourceUID, &index,
                    current.c_str(), previous, onlySelected, buffer.data(),
                    static_cast<DWORD>(buffer.size())))
                return;
            const auto terminator = std::find(buffer.begin(), buffer.end(), L'\0');
            if (terminator == buffer.end() || index < 0)
                return;
            std::wstring next(buffer.begin(), terminator);
            // The first result may move across the old numeric index after
            // sorting/refresh. Subsequent rejected candidates must progress
            // in the requested direction to avoid retry loops.
            if (next.empty() || next == current || next == state.path ||
                (!first && (previous ? index >= oldIndex : index <= oldIndex)))
                return;
            first = false;
            WindowState candidate;
            candidate.path = next;
            candidate.autoRotate = state.autoRotate;
            candidate.colors = state.colors;
            candidate.fullScreen = state.fullScreen;
            if (LoadSource(candidate))
            {
                navigation.index = index;
                CommitSource(hwnd, state, candidate, true);
                return;
            }
            if (endpoint)
                return;
            current = std::move(next);
        }
    }
    catch (...)
    {
        // The HWND callback must not leak C++ exceptions into USER32.
    }
}

void PasteClipboard(HWND hwnd, WindowState& state) noexcept
{
    try
    {
        DecodedImage image;
        if (SUCCEEDED(PasteImageFromClipboard(hwnd, image)))
        {
            std::vector<std::uint8_t> opaque;
            if (SUCCEEDED(PrepareOpaqueBgra(image, opaque,
                    ImageBackground(state.colors, state.fullScreen, 0))))
            {
                std::wstring clipboardPath(L"Clipboard");
                StopAnimation(hwnd, state);
                state.gif.Reset();
                state.frameDelayMs = 0;
                state.path = std::move(clipboardPath);
                state.hasFileSource = false;
                state.navigation.sourceUID = -1;
                state.navigation.index = -1;
                RefreshSourceSelection(state);
                state.image = std::move(image);
                state.opaque = std::move(opaque);
                state.selection = {};
                state.frame = 0;
                state.frameCount = 1;
                state.layout = ZoomLayout::Fit;
                state.zoom = kZoomScale;
                state.scrollX = state.scrollY = 0;
                state.drawWidth = state.drawHeight = 0;
                RefreshTitle(hwnd, state);
                RefreshLayout(hwnd, state);
                return;
            }
        }
    }
    catch (...)
    {
        // Preserve the prior image on failure.
    }
    MessageBoxW(hwnd, L"Clipboard does not contain a supported bitmap.",
                L"PictView", MB_OK | MB_ICONERROR);
}

// Scroll one wheel gesture using the host's line/character preference.
// Bound the number of messages by one viewport (as in the old renderer).
void ScrollWheel(HWND hwnd, WindowState& state, bool horizontal,
                 int delta, DWORD lines) noexcept
{
    if (!delta || !lines)
        return;
    const int page = horizontal ? state.pageWidth : state.pageHeight;
    if (page <= 0)
        return;
    const UINT command = delta > 0 ? SB_LINEUP : SB_LINEDOWN;
    if (lines == WHEEL_PAGESCROLL)
    {
        ScrollImage(hwnd, state, horizontal, delta > 0 ? SB_PAGEUP : SB_PAGEDOWN);
        return;
    }
    const auto count = (std::min)(lines, static_cast<DWORD>((std::max)(1, page / 16)));
    const auto distance = static_cast<std::int64_t>(delta > 0 ? delta : -delta) * count;
    const auto steps = (distance + WHEEL_DELTA - 1) / WHEEL_DELTA;
    for (std::int64_t i = 0; i < steps; ++i)
    {
        const int before = horizontal ? state.scrollX : state.scrollY;
        ScrollImage(hwnd, state, horizontal, command);
        if (before == (horizontal ? state.scrollX : state.scrollY))
            break;
    }
}

// Calculate five 256-bin histograms from the current unscaled WIC frame.
// Match PixelAccess.cpp::CalculateHistogram: RGBSum averages the three
// component counts per bin and luminosity truncates BT.601 luma. Inputs are
// normalized, unpremultiplied BGRA samples (alpha is not a channel).
void ShowHistogram(HWND hwnd, WindowState& state) noexcept
{
    if (!state.readInputPolicy || state.fileDialogActive)
        return;
    const auto policy = state.readInputPolicy();
    const auto& image = state.image;
    const auto rowBytes = static_cast<std::uint64_t>(image.width) * 4;
    const auto total = static_cast<std::uint64_t>(image.stride) * image.height;
    const auto pixels = static_cast<std::uint64_t>(image.width) * image.height;
    if (!policy.showHistogram || !image.width || !image.height ||
        rowBytes > image.stride || total > image.bgra.size() ||
        pixels > MAXDWORD / 3)
        return;

    DWORD data[5][256]{};
    const HCURSOR previousCursor = SetCursor(LoadCursor(nullptr, IDC_WAIT));
    for (UINT y = 0; y < image.height; ++y)
    {
        const auto* pixel = image.bgra.data() + static_cast<std::size_t>(y) * image.stride;
        for (UINT x = 0; x < image.width; ++x, pixel += 4)
        {
            const unsigned b = pixel[0], g = pixel[1], r = pixel[2];
            ++data[0][(299 * r + 587 * g + 114 * b) / 1000];
            ++data[1][r];
            ++data[2][g];
            ++data[3][b];
        }
    }
    for (unsigned i = 0; i < 256; ++i)
        data[4][i] = (data[1][i] + data[2][i] + data[3][i]) / 3;
    SetCursor(previousCursor);

    state.fileDialogActive = true;
    HidePipette(state);
    if (state.draggingImage)
        EndImageDrag(hwnd, state);
    DisarmAnimation(hwnd, state);
    policy.showHistogram(hwnd, data, &state.histogramWindow);
    state.histogramWindow = nullptr;
    state.fileDialogActive = false;
    if (IsWindow(hwnd))
        ArmAnimation(hwnd, state);
}

// Display the existing image-properties dialog using the decoded frame.
// Keep the borrowed image stable throughout the modal loop, including GIFs.
void ShowProperties(HWND hwnd, WindowState& state) noexcept
{
    if (!state.readInputPolicy || state.fileDialogActive || !state.image.width)
        return;
    const auto policy = state.readInputPolicy();
    if (!policy.showProperties)
        return;
    state.fileDialogActive = true;
    HidePipette(state);
    if (state.draggingImage)
        EndImageDrag(hwnd, state);
    DisarmAnimation(hwnd, state);
    policy.showProperties(hwnd, state.image, state.frame, state.frameCount,
                          state.frameDelayMs != 0 && state.frameCount > 1, state.hasFileSource);
    state.fileDialogActive = false;
    if (IsWindow(hwnd))
        ArmAnimation(hwnd, state);
}

// Reuse the original print dialog, holding the current pixels stable for
// its preview, printer setup and spool submission. Printer settings belong
// to this viewer until its thread unwinds (not to an HWND destroy callback).
void PrintCurrentImage(HWND hwnd, WindowState& state) noexcept
{
    if (!state.readInputPolicy || state.fileDialogActive || !state.image.width)
        return;
    const auto policy = state.readInputPolicy();
    if (!policy.printImage || !policy.releasePrintContext)
        return;
    if (state.printContext && state.releasePrintContext != policy.releasePrintContext)
        return;
    state.releasePrintContext = policy.releasePrintContext;
    state.fileDialogActive = true;
    HidePipette(state);
    if (state.draggingImage)
        EndImageDrag(hwnd, state);
    DisarmAnimation(hwnd, state);
    policy.printImage(hwnd, state.hasFileSource ? state.path.c_str() : state.caption.c_str(),
                      state.image, state.selection, &state.printContext);
    state.fileDialogActive = false;
    if (IsWindow(hwnd))
        ArmAnimation(hwnd, state);
}

// The EXIF dialog reads only the original exact source path. Clipboard
// images and formats not supported by the historical parser have no entry.
void ShowExif(HWND hwnd, WindowState& state) noexcept
{
    const auto kind = state.image.source.exifKind;
    if (!state.readInputPolicy || state.fileDialogActive || !state.hasFileSource ||
        kind == ImageExifKind::None)
        return;
    const auto policy = state.readInputPolicy();
    if (!policy.showExif)
        return;
    state.fileDialogActive = true;
    HidePipette(state);
    if (state.draggingImage)
        EndImageDrag(hwnd, state);
    DisarmAnimation(hwnd, state);
    policy.showExif(hwnd, state.path.c_str(), kind == ImageExifKind::Tiff);
    state.fileDialogActive = false;
    if (IsWindow(hwnd))
        ArmAnimation(hwnd, state);
}

// Use the original localized zoom/page dialogs through the plugin policy.
// A nested dialog may dispatch close/configuration messages, but cannot
// navigate or mutate the current frame through queued input or animation.
void ChooseZoomOrPage(HWND hwnd, WindowState& state, bool page) noexcept
{
    if (!state.readInputPolicy || state.fileDialogActive || !state.image.width)
        return;
    const auto policy = state.readInputPolicy();
    if (page ? (!policy.choosePage || state.frameCount < 2) : !policy.chooseZoom)
        return;
    state.fileDialogActive = true;
    HidePipette(state);
    if (state.draggingImage)
        EndImageDrag(hwnd, state);
    DisarmAnimation(hwnd, state);
    struct Restore
    {
        HWND hwnd;
        WindowState& state;
        ~Restore()
        {
            state.fileDialogActive = false;
            if (IsWindow(hwnd))
                ArmAnimation(hwnd, state);
        }
    } restore{hwnd, state};

    if (page)
    {
        DWORD selected = state.frame;
        if (policy.choosePage(hwnd, &selected, state.frameCount) && IsWindow(hwnd) &&
            selected < state.frameCount && selected != state.frame && LoadFrame(state, selected))
        {
            StopAnimation(hwnd, state);
            state.selection = {};
            RefreshLayout(hwnd, state);
        }
    }
    else
    {
        const auto factor = state.layout == ZoomLayout::Percent ?
            static_cast<std::int64_t>(state.zoom) :
            static_cast<std::int64_t>(state.drawWidth) * kZoomScale / state.image.width;
        int zoom = static_cast<int>(std::clamp(factor, std::int64_t{1},
                                             static_cast<std::int64_t>(kMaximumZoom)));
        if (policy.chooseZoom(hwnd, &zoom) && IsWindow(hwnd))
        {
            state.zoom = std::clamp(zoom, 1, kMaximumZoom);
            state.layout = ZoomLayout::Percent;
            RefreshLayout(hwnd, state);
        }
    }
}

// Explicit frame navigation retains the image if decoding fails.
void NavigateFrame(HWND hwnd, WindowState& state, bool previous, bool endpoint)
{
    StopAnimation(hwnd, state);
    if (!state.frameCount)
        return;
    const UINT next = endpoint ? (previous ? 0 : state.frameCount - 1) :
                      previous ? (state.frame > 0 ? state.frame - 1 : 0) :
                      (state.frame < state.frameCount - 1 ? state.frame + 1 : state.frame);
    if (next != state.frame && LoadFrame(state, next))
    {
        state.selection = {};
        RefreshLayout(hwnd, state);
    }
}

// Draws a decoded image without retaining any GDI resources between paints.
void DrawImage(WindowState& state, HWND hwnd, HDC dc)
{
    if (!dc)
        return;

    RECT client{};
    GetClientRect(hwnd, &client);
    const int saved = HasChildScrollBars(state) ? SaveDC(dc) : 0;
    struct RestorePaint { HDC dc; int saved; ~RestorePaint() { if (saved) RestoreDC(dc, saved); } } restore{dc, saved};
    if (HasChildScrollBars(state))
    {
        if (!saved)
            return;
        FillRect(dc, &client, reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1));
        client.right = (std::min)(client.right, static_cast<LONG>(state.pageWidth));
        client.top = state.viewportTop;
        client.bottom = (std::min)(client.bottom, static_cast<LONG>(
            static_cast<std::int64_t>(state.viewportTop) + state.pageHeight));
        if (client.right <= 0 || client.bottom <= client.top ||
            IntersectClipRect(dc, 0, client.top, client.right, client.bottom) == ERROR)
            return;
    }
    const COLORREF oldColor = SetDCBrushColor(dc, WorkspaceColor(state.colors, state.fullScreen));
    if (oldColor != CLR_INVALID)
    {
        FillRect(dc, &client, reinterpret_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
        SetDCBrushColor(dc, oldColor);
    }
    else
        FillRect(dc, &client, reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1));

    RECT destination{};
    if (state.drawWidth > 0 && state.drawHeight > 0)
    {
        const int x = state.drawWidth <= client.right
                    ? (client.right - state.drawWidth) / 2 : -state.scrollX;
        const int height = client.bottom - client.top;
        const int y = client.top + (state.drawHeight <= height
                    ? (height - state.drawHeight) / 2 : -state.scrollY);
        destination = {x, y, x + state.drawWidth, y + state.drawHeight};
    }
    else if (!FitImage(state.image.width, DisplayHeight(state), client, destination, false))
        return;

    PaintOpaqueBgraAt(dc, destination, state.image.width,
                      state.image.height, state.image.stride, state.opaque);
    // Keep cages in source coordinates so paint, print-client, zoom and
    // scrollbar movement agree. Draw from scratch rather than XORing stale
    // pixels in a window DC across asynchronous repaints.
    const auto drawCage = [&](const RECT& region)
    {
        if (IsRectEmpty(&region))
            return;
        const auto width = static_cast<std::int64_t>(destination.right) - destination.left;
        const auto height = static_cast<std::int64_t>(destination.bottom) - destination.top;
        RECT cage{
            static_cast<LONG>(destination.left + region.left * width / state.image.width),
            static_cast<LONG>(destination.top + region.top * height / state.image.height),
            static_cast<LONG>(destination.left +
                (region.right * width + state.image.width - 1) / state.image.width),
            static_cast<LONG>(destination.top +
                (region.bottom * height + state.image.height - 1) / state.image.height)};
        DrawFocusRect(dc, &cage);
    };
    drawCage(state.selection);
    const RECT working = WorkingRegion(state);
    if (!EqualRect(&working, &state.selection))
        drawCage(working);
}

// Snapshot only on the owning UI thread; no source mutation during queries.
NativeViewerMenuState MenuState(const WindowState& state, const NativeViewerInputPolicy& policy) noexcept
{
    NativeViewerMenuState menu;
    menu.image = state.image.width != 0;
    menu.file = menu.image && state.hasFileSource;
    menu.exif = menu.file && state.image.source.exifKind != ImageExifKind::None;
    menu.selection = !IsRectEmpty(&state.selection);
    menu.crop = menu.selection && !(state.frameDelayMs && state.frameCount > 1);
    menu.paste = IsClipboardFormatAvailable(CF_DIB) != FALSE ||
                 IsClipboardFormatAvailable(CF_DIBV5) != FALSE;
    menu.navigation = menu.file && state.navigation.navigate &&
        state.navigation.sourceUID >= 0 && state.sourceAvailable;
    menu.previousFile = state.previousFile;
    menu.nextFile = state.nextFile;
    menu.previousSelected = state.previousSelected;
    menu.nextSelected = state.nextSelected;
    menu.toggleSelection = menu.file && state.navigation.toggleSelection &&
        state.navigation.sourceUID >= 0 && state.navigation.index >= 0 && state.sourceAvailable;
    menu.sourceSelectionKnown = menu.file && state.sourceSelectionKnown;
    menu.sourceSelected = menu.sourceSelectionKnown && state.sourceSelected;
    menu.previousPage = state.frame > 0;
    menu.nextPage = state.frameCount > 0 && state.frame < state.frameCount - 1;
    menu.statusAvailable = state.statusContext != nullptr;
    menu.statusVisible = state.statusVisible;
    menu.fullScreen = state.fullScreen;
    menu.pipette = menu.image && policy.pipetteClass && policy.formatPipette;
    switch (state.tool)
    {
    case ViewerTool::Hand: menu.tool = NativeViewerStatusTool::Hand; break;
    case ViewerTool::Select: menu.tool = NativeViewerStatusTool::Select; break;
    case ViewerTool::Zoom: menu.tool = NativeViewerStatusTool::Zoom; break;
    case ViewerTool::Pipette: menu.tool = NativeViewerStatusTool::Pipette; break;
    }
    if (state.image.width)
        menu.zoomPercent = static_cast<int>(std::clamp(
            state.layout == ZoomLayout::Percent ? static_cast<std::int64_t>(state.zoom) / 1000 :
            static_cast<std::int64_t>(state.drawWidth) * 100 / state.image.width,
            std::int64_t{0}, static_cast<std::int64_t>(INT_MAX)));
    return menu;
}

void UpdateToolbar(WindowState& state) noexcept
{
    if (!state.menuContext || !state.readInputPolicy) return;
    const auto policy = state.readInputPolicy();
    if (policy.updateToolbar)
        policy.updateToolbar(state.menuContext, MenuState(state, policy));
}

void Paint(WindowState& state, HWND hwnd)
{
    PAINTSTRUCT paint{};
    HDC dc = BeginPaint(hwnd, &paint);
    if (dc)
        DrawImage(state, hwnd, dc);
    EndPaint(hwnd, &paint);
    if (state.tool == ViewerTool::Pipette)
        UpdatePipette(hwnd, state);
    UpdateStatusBar(hwnd, state);
    UpdateToolbar(state);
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

    // Suppress scrollbar layout while the style/placement is in transition.
    // Recompute against the actual window geometry, including on failure.
    struct Transition
    {
        HWND hwnd;
        WindowState& state;
        Transition(HWND window, WindowState& value) noexcept : hwnd(window), state(value)
        {
            state.updatingLayout = true;
        }
        ~Transition()
        {
            state.updatingLayout = false;
            RefreshLayout(hwnd, state);
        }
    } transition(hwnd, state);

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
        const LONG_PTR fullscreenStyle =
            (style & ~static_cast<LONG_PTR>(WS_OVERLAPPEDWINDOW | WS_HSCROLL | WS_VSCROLL)) |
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
        state.savedLayout = state.layout;
        state.savedZoom = state.zoom;
        state.savedScrollX = state.scrollX;
        state.savedScrollY = state.scrollY;
        state.layout = ZoomLayout::Fit;
        state.zoom = kZoomScale;
        state.scrollX = state.scrollY = 0;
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
        state.layout = state.savedLayout;
        state.zoom = state.savedZoom;
        state.scrollX = state.savedScrollX;
        state.scrollY = state.savedScrollY;
        // Restore the normal scroll position rather than preserving the
        // centre of the fullscreen viewport.
        state.drawWidth = state.drawHeight = 0;
    }
    state.fullScreen = entering;
    state.opaque = std::move(opaque);
}

// Execute an already-supported viewer operation without synthesizing keys
// or depending on the current modifier state. Unsupported resource IDs
// are deliberately not mapped by the plugin.
bool ExecuteViewerCommand(HWND hwnd, WindowState& state,
                          NativeViewerCommand command)
{
    using Command = NativeViewerCommand;
    switch (command)
    {
    case Command::None: return false;
    case Command::Open: OpenSource(hwnd, state); return true;
    case Command::Reload: ReloadSource(hwnd, state); return true;
    case Command::SaveCopy:
    {
        state.fileDialogActive = true;
        HidePipette(state);
        DisarmAnimation(hwnd, state);
        SaveCopy(hwnd, state);
        state.fileDialogActive = false;
        if (IsWindow(hwnd))
            ArmAnimation(hwnd, state);
        return true;
    }
    case Command::Properties: ShowProperties(hwnd, state); return true;
    case Command::Exif: ShowExif(hwnd, state); return true;
    case Command::Histogram: ShowHistogram(hwnd, state); return true;
    case Command::Print: PrintCurrentImage(hwnd, state); return true;
    case Command::About:
    case Command::Configuration:
    case Command::HelpContents:
    case Command::HelpIndex:
    case Command::HelpSearch:
        if (state.readInputPolicy)
        {
            const auto policy = state.readInputPolicy();
            if (policy.showAuxiliary)
            {
                state.fileDialogActive = true;
                HidePipette(state);
                DisarmAnimation(hwnd, state);
                policy.showAuxiliary(hwnd, command);
                state.fileDialogActive = false;
                if (IsWindow(hwnd)) ArmAnimation(hwnd, state);
            }
        }
        return true;
    case Command::Exit: DestroyWindow(hwnd); return true;
    case Command::Copy: CopySelectedRegion(hwnd, state); return true;
    case Command::Paste: PasteClipboard(hwnd, state); return true;
    case Command::SelectAll:
        state.selection = {0, 0, static_cast<LONG>(state.image.width),
                                 static_cast<LONG>(state.image.height)};
        InvalidateRect(hwnd, nullptr, FALSE);
        return true;
    case Command::Deselect:
        state.selection = {};
        InvalidateRect(hwnd, nullptr, FALSE);
        return true;
    case Command::Crop:
        if (CropSelectedRegion(state))
        {
            StopAnimation(hwnd, state);
            RefreshLayout(hwnd, state);
        }
        else
            MessageBoxW(hwnd, L"Select a region of a still image to crop.",
                        L"PictView", MB_OK | MB_ICONWARNING);
        return true;
    case Command::RotateLeft:
    case Command::RotateRight:
    case Command::Rotate180:
    case Command::FlipHorizontal:
    case Command::FlipVertical:
    {
        const auto transform = command == Command::RotateLeft ? ImageTransform::RotateCounterclockwise :
                               command == Command::RotateRight ? ImageTransform::RotateClockwise :
                               command == Command::Rotate180 ? ImageTransform::Rotate180 :
                               command == Command::FlipHorizontal ? ImageTransform::FlipHorizontal :
                               ImageTransform::FlipVertical;
        if (TransformFrame(state, transform))
        {
            StopAnimation(hwnd, state);
            RefreshLayout(hwnd, state);
        }
        return true;
    }
    case Command::ZoomIn: StepZoom(hwnd, state, true); return true;
    case Command::ZoomOut: StepZoom(hwnd, state, false); return true;
    case Command::ChooseZoom: ChooseZoomOrPage(hwnd, state, false); return true;
    case Command::ZoomMax:
    case Command::Fit:
    case Command::Width:
    case Command::Original:
        state.layout = command == Command::Fit ? ZoomLayout::Fit :
                       command == Command::Width ? ZoomLayout::Width : ZoomLayout::Percent;
        state.zoom = command == Command::ZoomMax ? kMaximumZoom : kZoomScale;
        RefreshLayout(hwnd, state);
        return true;
    case Command::FullScreen: ToggleFullScreen(hwnd, state); return true;
    case Command::PreviousPage:
    case Command::NextPage:
    case Command::FirstPage:
    case Command::LastPage:
        NavigateFrame(hwnd, state,
                      command == Command::PreviousPage || command == Command::FirstPage,
                      command == Command::FirstPage || command == Command::LastPage);
        return true;
    case Command::ChoosePage: ChooseZoomOrPage(hwnd, state, true); return true;
    case Command::Hand: SetViewerTool(hwnd, state, ViewerTool::Hand); return true;
    case Command::ZoomTool: SetViewerTool(hwnd, state, ViewerTool::Zoom); return true;
    case Command::SelectTool: SetViewerTool(hwnd, state, ViewerTool::Select); return true;
    case Command::Pipette:
        if (state.readInputPolicy)
        {
            const auto policy = state.readInputPolicy();
            if (policy.pipetteClass && policy.formatPipette)
                SetViewerTool(hwnd, state, state.tool == ViewerTool::Pipette ?
                              ViewerTool::Hand : ViewerTool::Pipette);
        }
        return true;
    case Command::PreviousFile:
    case Command::NextFile:
    case Command::PreviousSelected:
    case Command::NextSelected:
    case Command::FirstFile:
    case Command::LastFile:
        NavigateImage(hwnd, state,
                      command == Command::PreviousFile || command == Command::PreviousSelected ||
                          command == Command::LastFile,
                      command == Command::FirstFile || command == Command::LastFile,
                      command == Command::PreviousSelected || command == Command::NextSelected);
        return true;
    case Command::ToggleSourceSelection:
        if (state.hasFileSource && state.navigation.toggleSelection &&
            state.navigation.sourceUID >= 0 && state.navigation.index >= 0)
        {
            // Toggle exactly once, even if the subsequent read fails.
            state.navigation.toggleSelection(state.navigation.context,
                state.navigation.sourceUID, &state.navigation.index, state.path.c_str());
            RefreshSourceSelection(state);
            UpdateToolbar(state);
        }
        return true;
    }
    return false;
}

// Defer the selected resource command until the original SDK popup has
// unwound, so no command can destroy its active menu/decoder context.
bool ShowViewerContextMenu(HWND hwnd, WindowState& state, POINT screen) noexcept
{
    if (!state.menuContext || !state.readInputPolicy) return false;
    const auto policy = state.readInputPolicy();
    if (!policy.contextMenu) return false;
    if (state.fileDialogActive || state.regionDragging || state.draggingImage)
        return true;
    state.fileDialogActive = true;
    HidePipette(state);
    DisarmAnimation(hwnd, state);
    RefreshSourceSelection(state);
    const UINT command = policy.contextMenu(state.menuContext, screen, MenuState(state, policy));
    state.fileDialogActive = false;
    if (IsWindow(hwnd))
    {
        ArmAnimation(hwnd, state);
        if (command)
            PostMessageW(hwnd, WM_COMMAND, MAKEWPARAM(command, 0), 0);
    }
    return true;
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

    if (state && state->menuContext && state->readInputPolicy)
    {
        const auto policy = state->readInputPolicy();
        if (policy.toolbarZoomMessage && message == policy.toolbarZoomMessage)
        {
            if (!state->fileDialogActive && !state->regionDragging && !state->draggingImage &&
                wParam >= static_cast<WPARAM>(kMinimumZoom / 10) &&
                wParam <= static_cast<WPARAM>(kMaximumZoom / 10) && lParam == 0)
            {
                state->layout = ZoomLayout::Percent;
                state->zoom = static_cast<int>(wParam) * 10; // hundredths of percent
                RefreshLayout(hwnd, *state);
            }
            return 0;
        }
        if (policy.menuNotification && (message == policy.menuInitMessage ||
            message == policy.histogramSettingsMessage || message == policy.toolbarTooltipMessage ||
            message == policy.toolbarDropdownMessage))
        {
            const bool dropdown = message == policy.toolbarDropdownMessage;
            if (dropdown && (state->fileDialogActive || state->regionDragging || state->draggingImage))
                return 0;
            if (dropdown)
            {
                state->fileDialogActive = true;
                HidePipette(*state);
                DisarmAnimation(hwnd, *state);
            }
            if (message == policy.menuInitMessage && !state->fileDialogActive)
                RefreshSourceSelection(*state);
            LRESULT result = 0;
            const bool handled = policy.menuNotification(state->menuContext, message, wParam,
                lParam, MenuState(*state, policy), &result);
            if (dropdown)
            {
                state->fileDialogActive = false;
                if (IsWindow(hwnd)) ArmAnimation(hwnd, *state);
            }
            if (handled) return result;
        }
    }

    if (state && state->colorChangeMessage && message == state->colorChangeMessage)
    {
        if (state->readInputPolicy && state->readInputPolicy().showAuxiliary)
            state->autoRotate = state->readInputPolicy().autoRotate;
        RefreshColors(hwnd, *state);
        RefreshTitle(hwnd, *state);
        return 0;
    }

    if (state && state->readInputPolicy && state->readInputPolicy().histogramSettingsMessage &&
        message == state->readInputPolicy().histogramSettingsMessage)
    {
        if (state->histogramWindow && IsWindow(state->histogramWindow))
            SendMessageW(state->histogramWindow, message, wParam, lParam);
        if (state->statusBar)
            RefreshLayout(hwnd, *state);
        return 0;
    }

    // A common dialog owns the input during its nested message loop.
    // Keep painting, close and configuration notifications available, but
    // prevent synthetic or queued input from mutating the exported frame.
    if (state && state->fileDialogActive &&
        ((message >= WM_KEYFIRST && message <= WM_KEYLAST) ||
         (message >= WM_MOUSEFIRST && message <= WM_MOUSELAST) ||
         message == WM_HSCROLL || message == WM_VSCROLL))
        return 0;

    switch (message)
    {
    case WM_CREATE:
        if (state)
        {
            InitializeStatusChrome(hwnd, *state);
            if (state->menuContext)
            {
                AddClipboardFormatListener(hwnd);
                UpdateToolbar(*state);
            }
        }
        return 0;
    case WM_CLIPBOARDUPDATE:
        if (state) UpdateToolbar(*state);
        return 0;
    case WM_COMMAND:
        if (state && state->readInputPolicy && lParam == 0 &&
            (HIWORD(wParam) == 0 || HIWORD(wParam) == 1))
        {
            // Menus and accelerators can also send commands during a nested
            // dialog or captured drag. Do not mutate that active operation.
            if (state->fileDialogActive || state->regionDragging || state->draggingImage)
                return 0;
            const auto policy = state->readInputPolicy();
            const UINT id = LOWORD(wParam);
            if (state->menuContext && policy.toolbarCommand && id == policy.toolbarCommand)
            {
                if (policy.toggleToolbar && policy.toggleToolbar(state->menuContext))
                    RefreshLayout(hwnd, *state);
                return 0;
            }
            if (state->statusContext && policy.statusBarCommand && id == policy.statusBarCommand)
            {
                state->statusVisible = !state->statusVisible;
                if (policy.storeStatusBarVisible)
                    policy.storeStatusBarVisible(state->statusVisible);
                RefreshLayout(hwnd, *state);
                return 0;
            }
            if (policy.mapCommand)
            {
                try
                {
                    if (ExecuteViewerCommand(hwnd, *state, policy.mapCommand(id)))
                        return 0;
                }
                catch (...)
                {
                    // A C++ failure must not unwind through the HWND callback.
                    return 0;
                }
            }
        }
        break;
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
        if (state && state->regionTimer && wParam == state->regionTimer)
        {
            POINT point{};
            if (GetCapture() != hwnd)
            {
                CancelRegionDrag(hwnd, *state, false);
                return 0;
            }
            if (state->regionDragging && GetCursorPos(&point) && ScreenToClient(hwnd, &point))
            {
                if (point.x < 0)
                    ScrollImage(hwnd, *state, true, SB_LINEUP);
                else if (point.x >= state->pageWidth)
                    ScrollImage(hwnd, *state, true, SB_LINEDOWN);
                if (point.y < state->viewportTop)
                    ScrollImage(hwnd, *state, false, SB_LINEUP);
                else if (static_cast<std::int64_t>(point.y) >=
                         static_cast<std::int64_t>(state->viewportTop) + state->pageHeight)
                    ScrollImage(hwnd, *state, false, SB_LINEDOWN);
                UpdateRegionDrag(hwnd, *state, point, GetKeyState(VK_SHIFT) < 0,
                                 GetKeyState(VK_SPACE) < 0);
            }
            return 0;
        }
        if (state && state->animationTimer && wParam == state->animationTimer)
        {
            DisarmAnimation(hwnd, *state);
            if (state->animationPlaying && state->frameCount > 1)
            {
                const UINT next = state->frame + 1 < state->frameCount ? state->frame + 1 : 0;
                const UINT oldWidth = state->image.width, oldHeight = state->image.height;
                if (LoadFrame(*state, next))
                {
                    if (state->image.width != oldWidth || state->image.height != oldHeight)
                        CancelRegionDrag(hwnd, *state);
                    RefreshLayout(hwnd, *state);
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
        if (state)
            RefreshLayout(hwnd, *state);
        return 0;
    case WM_HSCROLL:
    case WM_VSCROLL:
        if (state)
        {
            const bool horizontal = message == WM_HSCROLL;
            const HWND child = horizontal ? state->horizontalBar : state->verticalBar;
            if ((!HasChildScrollBars(*state) && lParam == 0) ||
                (HasChildScrollBars(*state) && reinterpret_cast<HWND>(lParam) == child))
            {
                if (LOWORD(wParam) == SB_ENDSCROLL && HasChildScrollBars(*state) && GetFocus() == child)
                    SetFocus(hwnd);
                else
                    ScrollImage(hwnd, *state, horizontal, LOWORD(wParam));
                return 0;
            }
        }
        break;
    case WM_MOUSELEAVE:
        if (state)
        {
            HidePipette(*state);
            UpdateStatusBar(hwnd, *state, true);
        }
        return 0;
    case WM_ACTIVATE:
        if (state)
        {
            if (LOWORD(wParam) != WA_INACTIVE && !state->fileDialogActive)
                RefreshSourceSelection(*state);
            UpdateToolbar(*state);
        }
        if (state && LOWORD(wParam) == WA_INACTIVE)
        {
            HidePipette(*state);
            UpdateStatusBar(hwnd, *state, true);
        }
        break;
    case WM_ENABLE:
        if (state && !wParam)
        {
            HidePipette(*state);
            UpdateStatusBar(hwnd, *state, true);
        }
        break;
    case WM_RBUTTONDOWN:
        if (state)
        {
            POINT screen{static_cast<short>(LOWORD(lParam)),
                         static_cast<short>(HIWORD(lParam))};
            if (ClientToScreen(hwnd, &screen) && ShowViewerContextMenu(hwnd, *state, screen))
                return 0;
        }
        break;
    case WM_CONTEXTMENU:
        if (state && state->menuContext)
        {
            // Right-button down already handled mouse context menus.
            // A keyboard-generated WM_CONTEXTMENU has the sentinel (-1,-1).
            if (lParam == -1)
            {
                POINT screen{0, state->viewportTop};
                if (ClientToScreen(hwnd, &screen))
                    ShowViewerContextMenu(hwnd, *state, screen);
            }
            return 0;
        }
        break;
    case WM_LBUTTONDOWN:
        if (state)
        {
            POINT point{static_cast<short>(LOWORD(lParam)),
                        static_cast<short>(HIWORD(lParam))};
            const bool control = (wParam & MK_CONTROL) != 0;
            const bool shift = (wParam & MK_SHIFT) != 0;
            if (state->tool == ViewerTool::Pipette)
            {
                if (GetKeyState(VK_MENU) >= 0 && control != shift)
                    ZoomAtPoint(hwnd, *state, point, control);
                return 0;
            }
            if (state->tool != ViewerTool::Hand)
            {
                if (state->tool == ViewerTool::Zoom && GetKeyState(VK_MENU) >= 0 &&
                    control != shift)
                    StepZoom(hwnd, *state, control);
                else
                    StartRegionDrag(hwnd, *state, point);
                return 0;
            }
            if (GetKeyState(VK_MENU) >= 0 && control != shift)
                ZoomAtPoint(hwnd, *state, point, control);
            else if ((state->drawWidth > state->pageWidth ||
                      state->drawHeight > state->pageHeight) &&
                     ClientToScreen(hwnd, &point))
            {
                state->dragPosition = point;
                SetCapture(hwnd);
                state->draggingImage = GetCapture() == hwnd;
                if (state->draggingImage)
                    RefreshViewerCursor(hwnd, *state);
            }
            return 0;
        }
        break;
    case WM_MOUSEMOVE:
        if (state && state->statusContext)
        {
            TRACKMOUSEEVENT tracking{sizeof(tracking), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&tracking);
            UpdateStatusBar(hwnd, *state);
        }
        if (state && state->tool == ViewerTool::Pipette)
        {
            UpdatePipette(hwnd, *state);
            return 0;
        }
        if (state && state->regionDragging && GetCapture() == hwnd)
        {
            if (!(wParam & MK_LBUTTON))
                CancelRegionDrag(hwnd, *state);
            else
                UpdateRegionDrag(hwnd, *state,
                    POINT{static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam))},
                    (wParam & MK_SHIFT) != 0, GetKeyState(VK_SPACE) < 0);
            return 0;
        }
        if (state && state->draggingImage && GetCapture() == hwnd)
        {
            if (!(wParam & MK_LBUTTON))
            {
                EndImageDrag(hwnd, *state);
                return 0;
            }
            POINT point{static_cast<short>(LOWORD(lParam)),
                        static_cast<short>(HIWORD(lParam))};
            if (ClientToScreen(hwnd, &point))
            {
                const auto dx = static_cast<std::int64_t>(point.x) - state->dragPosition.x;
                const auto dy = static_cast<std::int64_t>(point.y) - state->dragPosition.y;
                state->dragPosition = point;
                SetImageScroll(hwnd, *state, true, state->scrollX - dx);
                SetImageScroll(hwnd, *state, false, state->scrollY - dy);
            }
            return 0;
        }
        break;
    case WM_LBUTTONUP:
    case WM_CANCELMODE:
        if (state && state->regionDragging)
        {
            if (message == WM_LBUTTONUP)
                FinishRegionDrag(hwnd, *state,
                    POINT{static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam))});
            else
                CancelRegionDrag(hwnd, *state);
            return 0;
        }
        if (state && state->draggingImage)
        {
            EndImageDrag(hwnd, *state);
            return 0;
        }
        break;
    case WM_CAPTURECHANGED:
        if (state)
        {
            CancelRegionDrag(hwnd, *state, false);
            state->draggingImage = false;
            RefreshViewerCursorUnderMouse(hwnd, *state);
        }
        break;
    case WM_SETCURSOR:
        if (state && reinterpret_cast<HWND>(wParam) == hwnd && LOWORD(lParam) == HTCLIENT)
        {
            RefreshViewerCursor(hwnd, *state);
            return TRUE;
        }
        break;
    case WM_KEYUP:
    case WM_SYSKEYUP:
    case WM_SYSKEYDOWN:
        if (state && (wParam == VK_CONTROL || wParam == VK_SHIFT || wParam == VK_MENU))
            RefreshViewerCursorUnderMouse(hwnd, *state);
        break;
    case WM_LBUTTONDBLCLK:
        if (state && state->tool != ViewerTool::Hand && state->tool != ViewerTool::Pipette)
            return SendMessageW(hwnd, WM_LBUTTONDOWN, wParam, lParam);
        if (state && !(wParam & (MK_CONTROL | MK_SHIFT)))
        {
            ToggleFullScreen(hwnd, *state);
            return 0;
        }
        break;
    case WM_MOUSEWHEEL:
        if (state)
        {
            if (state->regionDragging)
                return 0;
            const int delta = GET_WHEEL_DELTA_WPARAM(wParam);
            if (!delta)
                return 0;
            if (!state->readInputPolicy)
                StepZoom(hwnd, *state, delta > 0);
            else
            {
                const auto policy = state->readInputPolicy();
                const UINT keys = GET_KEYSTATE_WPARAM(wParam);
                if (keys & MK_SHIFT)
                    ScrollWheel(hwnd, *state, true, delta, policy.wheelChars);
                else if (keys & MK_CONTROL)
                    StepZoom(hwnd, *state, delta > 0);
                else if (policy.pageScroll)
                    ScrollWheel(hwnd, *state, false, delta, policy.wheelLines);
                else if (policy.wheelLines)
                    NavigateImage(hwnd, *state, delta > 0, false, false);
            }
            return 0;
        }
        break;
    case WM_MOUSEHWHEEL:
        if (state && state->readInputPolicy)
        {
            if (state->regionDragging)
                return 0;
            ScrollWheel(hwnd, *state, true, -GET_WHEEL_DELTA_WPARAM(wParam),
                        state->readInputPolicy().wheelChars);
            return 0;
        }
        break;
    case WM_KEYDOWN:
        if (state)
        {
            if (wParam == VK_CONTROL || wParam == VK_SHIFT || wParam == VK_MENU)
                RefreshViewerCursorUnderMouse(hwnd, *state);
            // During a captured cage, only Escape cancels. SHIFT and SPACE
            // are read by mouse/timer updates, not file navigation.
            if (state->regionDragging && wParam != VK_ESCAPE)
                return 0;
            switch (wParam)
            {
            case VK_APPS:
            case VK_F10:
                if ((wParam == VK_APPS || GetKeyState(VK_SHIFT) < 0) &&
                    (lParam & (1L << 30)) == 0)
                {
                    POINT screen{0, state->viewportTop};
                    if (ClientToScreen(hwnd, &screen) && ShowViewerContextMenu(hwnd, *state, screen))
                        return 0;
                }
                break;
            case VK_F1:
                if ((lParam & (1L << 30)) == 0 && state->readInputPolicy &&
                    state->readInputPolicy().showAuxiliary)
                {
                    ExecuteViewerCommand(hwnd, *state, NativeViewerCommand::HelpContents);
                    return 0;
                }
                break;
            case VK_F9:
                if (state->menuContext && state->readInputPolicy && (lParam & (1L << 30)) == 0)
                {
                    const auto policy = state->readInputPolicy();
                    if (policy.toggleToolbar && policy.toggleToolbar(state->menuContext))
                        RefreshLayout(hwnd, *state);
                    return 0;
                }
                break;
            case VK_ESCAPE:
                if (state->regionDragging)
                    CancelRegionDrag(hwnd, *state);
                else if (state->draggingImage)
                    EndImageDrag(hwnd, *state);
                else
                    DestroyWindow(hwnd);
                return 0;
            case VK_F11:
                if ((lParam & (1L << 30)) == 0) // ignore key autorepeat
                    ToggleFullScreen(hwnd, *state);
                return 0;
            case VK_ADD:
                if (GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_SHIFT) >= 0)
                {
                    state->layout = ZoomLayout::Percent;
                    state->zoom = kMaximumZoom;
                    RefreshLayout(hwnd, *state);
                    return 0;
                }
                [[fallthrough]];
            case VK_OEM_PLUS:
                StepZoom(hwnd, *state, true);
                return 0;
            case 'E':
                if (GetKeyState(VK_CONTROL) >= 0 && GetKeyState(VK_SHIFT) >= 0 &&
                    (lParam & (1L << 30)) == 0)
                    ShowExif(hwnd, *state);
                return 0;
            case VK_F3:
            case 'I':
                if (GetKeyState(VK_CONTROL) >= 0 && GetKeyState(VK_SHIFT) >= 0 &&
                    (lParam & (1L << 30)) == 0)
                    ShowProperties(hwnd, *state);
                return 0;
            case VK_MULTIPLY:
            case 'M':
                if (GetKeyState(VK_CONTROL) >= 0 && GetKeyState(VK_SHIFT) >= 0 &&
                    (lParam & (1L << 30)) == 0)
                    ChooseZoomOrPage(hwnd, *state, false);
                return 0;
            case 'G':
                if (GetKeyState(VK_CONTROL) >= 0 && GetKeyState(VK_SHIFT) >= 0 &&
                    (lParam & (1L << 30)) == 0)
                    ChooseZoomOrPage(hwnd, *state, true);
                return 0;
            case VK_SUBTRACT:
            case VK_OEM_MINUS:
                StepZoom(hwnd, *state, false);
                return 0;
            case VK_F5:
            case VK_F6:
            case VK_F7:
                state->layout = wParam == VK_F5 ? ZoomLayout::Fit :
                                wParam == VK_F6 ? ZoomLayout::Width : ZoomLayout::Percent;
                state->zoom = kZoomScale;
                RefreshLayout(hwnd, *state);
                return 0;
            case VK_HOME:
            case VK_END:
                if (GetKeyState(VK_CONTROL) < 0)
                    NavigateFrame(hwnd, *state, wParam == VK_HOME, true);
                else
                    ScrollImage(hwnd, *state, true, GetKeyState(VK_SHIFT) < 0 ?
                        (wParam == VK_HOME ? SB_TOP : SB_BOTTOM) :
                        (wParam == VK_HOME ? SB_PAGEUP : SB_PAGEDOWN));
                return 0;
            case VK_LEFT:
            case VK_RIGHT:
                if (GetKeyState(VK_CONTROL) < 0)
                    NavigateFrame(hwnd, *state, wParam == VK_LEFT, false);
                else
                    ScrollImage(hwnd, *state, true, wParam == VK_LEFT ? SB_LINEUP : SB_LINEDOWN);
                return 0;
            case VK_UP:
            case VK_DOWN:
                ScrollImage(hwnd, *state, false, wParam == VK_UP ? SB_LINEUP : SB_LINEDOWN);
                return 0;
            case VK_INSERT:
                if (state->navigation.toggleSelection && state->navigation.sourceUID >= 0 &&
                    state->navigation.index >= 0 && !(GetKeyState(VK_CONTROL) < 0) &&
                    !(GetKeyState(VK_SHIFT) < 0))
                {
                    ExecuteViewerCommand(hwnd, *state, NativeViewerCommand::ToggleSourceSelection);
                    return 0;
                }
                // Original Ctrl+Insert/Shift+Insert are clipboard shortcuts.
                if (GetKeyState(VK_SHIFT) < 0 && !(GetKeyState(VK_CONTROL) < 0))
                {
                    PasteClipboard(hwnd, *state);
                    return 0;
                }
                if (GetKeyState(VK_CONTROL) < 0 && !(GetKeyState(VK_SHIFT) < 0))
                {
                    CopySelectedRegion(hwnd, *state);
                    return 0;
                }
                break;
            case VK_SPACE:
            case VK_BACK:
                if (state->navigation.navigate)
                {
                    if (state->draggingImage)
                        return 0;
                    const bool shift = GetKeyState(VK_SHIFT) < 0;
                    const bool control = GetKeyState(VK_CONTROL) < 0;
                    NavigateImage(hwnd, *state, wParam == VK_BACK, shift && !control, control && !shift);
                    return 0;
                }
                break;
            case VK_NEXT:
            case VK_PRIOR:
            {
                const bool previous = wParam == VK_PRIOR;
                if (!state->readInputPolicy || GetKeyState(VK_CONTROL) < 0)
                    NavigateFrame(hwnd, *state, previous, false);
                else if (GetKeyState(VK_SHIFT) < 0)
                    ScrollImage(hwnd, *state, false, previous ? SB_TOP : SB_BOTTOM);
                else if (state->readInputPolicy().pageScroll)
                    ScrollImage(hwnd, *state, false, previous ? SB_PAGEUP : SB_PAGEDOWN);
                else
                    NavigateImage(hwnd, *state, previous, false, false);
                return 0;
            }
            case 'V':
                if (GetKeyState(VK_CONTROL) < 0)
                {
                    PasteClipboard(hwnd, *state);
                    return 0;
                }
                if (TransformFrame(*state, ImageTransform::FlipVertical))
                {
                    StopAnimation(hwnd, *state);
                    RefreshLayout(hwnd, *state);
                }
                return 0;
            case 'A':
                if (GetKeyState(VK_CONTROL) < 0)
                {
                    state->selection = {0, 0, static_cast<LONG>(state->image.width),
                                             static_cast<LONG>(state->image.height)};
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
                else
                    SetViewerTool(hwnd, *state, ViewerTool::Hand);
                return 0;
            case 'D':
                if (GetKeyState(VK_CONTROL) < 0)
                {
                    state->selection = {};
                    InvalidateRect(hwnd, nullptr, FALSE);
                    return 0;
                }
                break;
            case 'Z':
                if (GetKeyState(VK_CONTROL) >= 0)
                {
                    SetViewerTool(hwnd, *state, ViewerTool::Zoom);
                    return 0;
                }
                break;
            case 'C':
                if (GetKeyState(VK_CONTROL) < 0)
                    CopySelectedRegion(hwnd, *state);
                else if (CropSelectedRegion(*state))
                {
                    StopAnimation(hwnd, *state);
                    RefreshLayout(hwnd, *state);
                }
                else
                    MessageBoxW(hwnd, L"Select a region of a still image to crop.",
                                L"PictView", MB_OK | MB_ICONWARNING);
                return 0;
            case 'P':
                if (GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_SHIFT) >= 0)
                {
                    if ((lParam & (1L << 30)) == 0)
                        PrintCurrentImage(hwnd, *state);
                    return 0;
                }
                if (GetKeyState(VK_CONTROL) >= 0 && GetKeyState(VK_SHIFT) >= 0 &&
                    state->readInputPolicy)
                {
                    const auto policy = state->readInputPolicy();
                    if (policy.pipetteClass && policy.formatPipette)
                    {
                        SetViewerTool(hwnd, *state, state->tool == ViewerTool::Pipette ?
                            ViewerTool::Hand : ViewerTool::Pipette);
                        return 0;
                    }
                }
                break;
            case 'O':
                if (GetKeyState(VK_CONTROL) < 0 && GetKeyState(VK_SHIFT) >= 0)
                {
                    OpenSource(hwnd, *state);
                    return 0;
                }
                break;
            case 'S':
                if (GetKeyState(VK_CONTROL) < 0)
                {
                    if (state->draggingImage)
                        EndImageDrag(hwnd, *state);
                    ExecuteViewerCommand(hwnd, *state, NativeViewerCommand::SaveCopy);
                    return 0;
                }
                SetViewerTool(hwnd, *state, ViewerTool::Select);
                return 0;
            case 'R':
                if (GetKeyState(VK_CONTROL) < 0)
                {
                    ReloadSource(hwnd, *state);
                    return 0;
                }
                if (TransformFrame(*state, GetKeyState(VK_SHIFT) < 0 ?
                        ImageTransform::RotateCounterclockwise : ImageTransform::RotateClockwise))
                {
                    StopAnimation(hwnd, *state);
                    RefreshLayout(hwnd, *state);
                }
                return 0;
            case 'L':
            case 'T':
                if (GetKeyState(VK_CONTROL) < 0)
                    break;
                if (TransformFrame(*state, wParam == 'L' ?
                        ImageTransform::RotateCounterclockwise : ImageTransform::Rotate180))
                {
                    StopAnimation(hwnd, *state);
                    RefreshLayout(hwnd, *state);
                }
                return 0;
            case 'H':
                if (GetKeyState(VK_CONTROL) < 0)
                {
                    if (GetKeyState(VK_SHIFT) >= 0 && (lParam & (1L << 30)) == 0)
                        ShowHistogram(hwnd, *state);
                    return 0;
                }
                if (TransformFrame(*state, ImageTransform::FlipHorizontal))
                {
                    StopAnimation(hwnd, *state);
                    RefreshLayout(hwnd, *state);
                }
                return 0;
            case '0':
                state->layout = ZoomLayout::Fit;
                RefreshLayout(hwnd, *state);
                return 0;
            }
        }
        break;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        if (state)
        {
            if (state->menuContext) RemoveClipboardFormatListener(hwnd);
            ClosePipette(*state);
            CancelRegionDrag(hwnd, *state);
            StopAnimation(hwnd, *state);
        }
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
                         UINT colorChangeMessage, NativeViewerZoom initialZoom,
                         NativeViewerNavigation navigation,
                         ViewerInputPolicyProvider readInputPolicy) noexcept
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
        state.navigation = navigation;
        state.readInputPolicy = readInputPolicy;
        if (initialZoom == NativeViewerZoom::ShrinkToWidth)
            state.layout = ZoomLayout::Width;
        else if (initialZoom == NativeViewerZoom::Original)
            state.layout = ZoomLayout::Percent;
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

        if (!LoadSource(state) || !RegisterViewer(instance))
        {
            notify();
            return 1;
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

        // Keep the CREATESTRUCT caption storage alive during any nested
        // initial WM_SIZE that refreshes state.caption.
        const auto title = ViewerTitle(state);
        state.caption = title;
        hwnd = CreateWindowExW(alwaysOnTop ? WS_EX_TOPMOST : 0,
                               kViewerClass, title.c_str(),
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
        state.viewerReady = true;

        ShowWindow(hwnd, showCommand);
        // SW_SHOWNOACTIVATE does not deliver the normal activation refresh.
        if (!state.navigationProbed)
            RefreshSourceSelection(state);
        if (initialZoom == NativeViewerZoom::FullScreen)
            ToggleFullScreen(hwnd, state);
        RefreshLayout(hwnd, state);
        UpdateWindow(hwnd);
        ArmAnimation(hwnd, state);
        MSG message{};
        while (GetMessageW(&message, nullptr, 0, 0) > 0)
        {
            if (state.menuContext && state.readInputPolicy && !state.fullScreen &&
                !state.fileDialogActive && !state.draggingImage && !state.regionDragging &&
                IsWindowEnabled(hwnd))
            {
                const auto policy = state.readInputPolicy();
                if (policy.menuMessage && policy.menuMessage(state.menuContext, &message))
                    continue;
            }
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
                         UINT colorChangeMessage, NativeViewerZoom initialZoom,
                         NativeViewerNavigation navigation,
                         ViewerInputPolicyProvider readInputPolicy) noexcept
{
    return RunNativeViewerImpl(path, nullptr, instance, left, top, width, height,
                               showCommand, alwaysOnTop, returnLock, lock, lockOwner,
                               ready, created, onOpen, onClose, autoRotate,
                               readColors, colorChangeMessage, initialZoom, navigation, readInputPolicy);
}

unsigned RunNativeViewerW(const wchar_t* path, HINSTANCE instance,
                          int left, int top, int width, int height,
                          UINT showCommand, BOOL alwaysOnTop,
                          BOOL returnLock, HANDLE* lock, BOOL* lockOwner,
                          HANDLE ready, BOOL* created,
                          void (*onOpen)(HWND), void (*onClose)(HWND),
                          bool autoRotate, ViewerColorProvider readColors,
                         UINT colorChangeMessage, NativeViewerZoom initialZoom,
                         NativeViewerNavigation navigation,
                         ViewerInputPolicyProvider readInputPolicy) noexcept
{
    return RunNativeViewerImpl(nullptr, path, instance, left, top, width, height,
                               showCommand, alwaysOnTop, returnLock, lock, lockOwner,
                               ready, created, onOpen, onClose, autoRotate,
                               readColors, colorChangeMessage, initialZoom, navigation, readInputPolicy);
}

void UnregisterNativeViewerClass(HINSTANCE instance) noexcept
{
    UnregisterClassW(kViewerClass, instance);
}
} // namespace pictview::wic

// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <windows.h>
#include <string>
#include <cstddef>
#include "../shared/spl_unicode.h"

namespace pictview::wic
{
struct DecodedImage;
// Convert a legacy plug-in SDK path to UTF-16 without code-page best-fit.
// The original ANSI API cannot represent arbitrary UTF-16 names. Reject
// invalid or non-round-trippable input rather than guessing an alias.
bool ConvertSdkPath(const char* path, std::wstring& output) noexcept;

// Called on the existing Salamander viewer thread. Takes ownership only of
// local COM, HWND, and decoded pixels. Caller owns the synchronization HANDLEs.
// Always signals 'ready' once and never accesses 'created' or 'lockOwner' after
// signaling it. 'onOpen'/'onClose' attach to Salamander's viewer window queue.
void UnregisterNativeViewerClass(HINSTANCE instance) noexcept;

// The existing color configuration is published as a coherent snapshot.
// A provider is optional; the change message is the existing plugin broadcast.
struct NativeViewerColors
{
    COLORREF workspace = RGB(255, 255, 255);
    COLORREF transparent = RGB(255, 255, 255);
    COLORREF fullWorkspace = RGB(0, 0, 0);
    COLORREF fullTransparent = RGB(255, 255, 255);
};
using ViewerColorProvider = NativeViewerColors (*)() noexcept;

// Internal startup policy, mapped from the existing PictView registry option.
enum class NativeViewerZoom { ShrinkToFit, ShrinkToWidth, Original, FullScreen };

// Original status bar presentation contract. All coordinates describe
// unscaled source pixels, including the half-open selection's dimensions.
enum class NativeViewerStatusTool { Hand, Select, Zoom, Pipette };
struct NativeViewerStatus
{
    NativeViewerStatusTool tool = NativeViewerStatusTool::Hand;
    bool cursorValid = false, anchorValid = false;
    POINT cursor{}, anchor{};
    UINT imageWidth = 0, imageHeight = 0;
    UINT width = 0, height = 0;
    COLORREF color = 0;
};

// Internal semantic commands: the plugin maps its existing resource IDs to
// these values without exposing resource dependencies to standalone callers.
enum class NativeViewerCommand
{
    None, Open, Reload, SaveCopy, Properties, Exif, Histogram, Print, Exit,
    Copy, Paste, SelectAll, Deselect, Crop, RotateLeft, RotateRight, Rotate180,
    FlipHorizontal, FlipVertical, ZoomIn, ZoomOut, ZoomMax, ChooseZoom, Fit,
    Width, Original, FullScreen, PreviousPage, NextPage, FirstPage, LastPage,
    ChoosePage, Hand, ZoomTool, SelectTool, Pipette, PreviousFile, NextFile,
    PreviousSelected, NextSelected, FirstFile, LastFile, ToggleSourceSelection,
    About, HelpContents, HelpIndex, HelpSearch, Configuration
};

// Menu state is read on the owning viewer thread, never via mutable globals.
struct NativeViewerMenuState
{
    bool image = false, file = false, exif = false, selection = false, crop = false;
    bool paste = false, navigation = false, toggleSelection = false;
    bool previousFile = true, nextFile = true;
    bool previousSelected = true, nextSelected = true;
    bool sourceSelectionKnown = false, sourceSelected = false;
    bool previousPage = false, nextPage = false, statusAvailable = false;
    bool statusVisible = false, fullScreen = false, pipette = false;
    NativeViewerStatusTool tool = NativeViewerStatusTool::Hand;
    int zoomPercent = 0;
};

// The plugin supplies a thread-safe snapshot of the existing input policy.
// Standalone callers without a provider retain native viewer defaults.
struct NativeViewerInputPolicy
{
    bool pageScroll;
    DWORD wheelLines;
    DWORD wheelChars;
    bool showFullPath = true;
    // Borrowed resource modules remain loaded for the viewer's lifetime.
    // Zero IDs preserve the standalone viewer's resource-independent fallback.
    HINSTANCE resourceModule = nullptr;
    HINSTANCE languageModule = nullptr;
    UINT handCursor = 0;
    UINT dragCursor = 0;
    UINT zoomInCursor = 0;
    UINT zoomOutCursor = 0;
    UINT openFilter = 0;
    NativeViewerZoom configuredZoom = NativeViewerZoom::ShrinkToFit;
    UINT selectionCursor = 0;
    UINT titleSingle = 0;
    UINT titleMulti = 0;
    UINT pluginName = 0;
    UINT cmykLabel = 0;
    UINT clipboardLabel = 0;
    // Existing SDK plural expansion is supplied by the plugin, not needed
    // by resource-independent native callers.
    bool (*formatColorCount)(UINT count, std::wstring& result) noexcept = nullptr;
    // Reuse the original plugin cursor, tooltip window class and localized
    // color formatter. The class borrows a stable ANSI text buffer.
    UINT pipetteCursor = 0;
    const char* pipetteClass = nullptr;
    bool pipetteHex = false;
    bool (*formatPipette)(bool hexadecimal, bool inImage, LONG x, LONG y,
                          COLORREF color, char* buffer, std::size_t capacity) noexcept = nullptr;
    // Existing plugin histogram UI; five channels in its historical order.
    void (*showHistogram)(HWND owner, DWORD (*data)[256], HWND* activeWindow) noexcept = nullptr;
    UINT histogramSettingsMessage = 0;
    bool (*chooseZoom)(HWND owner, int* zoom) noexcept = nullptr;
    bool (*choosePage)(HWND owner, DWORD* page, DWORD pageCount) noexcept = nullptr;
    void (*showProperties)(HWND owner, const DecodedImage& image, UINT page,
                           UINT pageCount, bool animated, bool fileSource) noexcept = nullptr;
    void (*showExif)(HWND owner, const wchar_t* path, bool tiffLike) noexcept = nullptr;
    void (*printImage)(HWND owner, const wchar_t* title, const DecodedImage& image,
                       const RECT& selection, void** context) noexcept = nullptr;
    void (*releasePrintContext)(void* context) noexcept = nullptr;
    bool statusBarVisible = false;
    UINT statusBarCommand = 0;
    HWND (*createStatusBar)(HWND owner, void** context) noexcept = nullptr;
    void (*updateStatusBar)(void* context, const NativeViewerStatus& status) noexcept = nullptr;
    void (*releaseStatusBar)(void* context) noexcept = nullptr;
    void (*storeStatusBarVisible)(bool visible) noexcept = nullptr;
    NativeViewerCommand (*mapCommand)(UINT id) noexcept = nullptr;
    HWND (*createMenuBar)(HWND owner, void** context) noexcept = nullptr;
    int (*layoutMenuBar)(void* context, int width, int height, bool visible) noexcept = nullptr;
    bool (*menuMessage)(void* context, const MSG* message) noexcept = nullptr;
    bool (*menuNotification)(void* context, UINT message, WPARAM wParam, LPARAM lParam,
                             const NativeViewerMenuState& state, LRESULT* result) noexcept = nullptr;
    void (*releaseMenuBar)(void* context) noexcept = nullptr;
    UINT menuInitMessage = 0;
    UINT toolbarCommand = 0, toolbarTooltipMessage = 0, toolbarDropdownMessage = 0;
    UINT toolbarZoomMessage = 0;
    bool (*toggleToolbar)(void* context) noexcept = nullptr;
    void (*updateToolbar)(void* context, const NativeViewerMenuState& state) noexcept = nullptr;
    UINT (*contextMenu)(void* context, POINT screen, const NativeViewerMenuState& state) noexcept = nullptr;
    void (*showAuxiliary)(HWND owner, NativeViewerCommand command) noexcept = nullptr;
    bool autoRotate = false;
};
using ViewerInputPolicyProvider = NativeViewerInputPolicy (*)() noexcept;

struct NativeViewerNavigation
{
    SalamanderSdk::UnicodeViewerNavigateW navigate = nullptr;
    void* context = nullptr;
    int sourceUID = -1;
    int index = -1;
    SalamanderSdk::UnicodeViewerToggleSelectionW toggleSelection = nullptr;
    SalamanderSdk::UnicodeViewerQuerySelectionW querySelection = nullptr;
    SalamanderSdk::UnicodeViewerProbeW probe = nullptr;
};

unsigned RunNativeViewer(const char* path, HINSTANCE instance,
                         int left, int top, int width, int height,
                         UINT showCommand, BOOL alwaysOnTop,
                         BOOL returnLock, HANDLE* lock, BOOL* lockOwner,
                         HANDLE ready, BOOL* created,
                         void (*onOpen)(HWND), void (*onClose)(HWND),
                         bool autoRotate = false,
                         ViewerColorProvider readColors = nullptr,
                         UINT colorChangeMessage = 0,
                         NativeViewerZoom initialZoom = NativeViewerZoom::ShrinkToFit,
                         NativeViewerNavigation navigation = {},
                         ViewerInputPolicyProvider readInputPolicy = nullptr) noexcept;

// Native SDK entry: retain the exact UTF-16 path, with the same HWND, ready
// and lock contract as the legacy ANSI entry point.
unsigned RunNativeViewerW(const wchar_t* path, HINSTANCE instance,
                          int left, int top, int width, int height,
                          UINT showCommand, BOOL alwaysOnTop,
                          BOOL returnLock, HANDLE* lock, BOOL* lockOwner,
                          HANDLE ready, BOOL* created,
                          void (*onOpen)(HWND), void (*onClose)(HWND),
                          bool autoRotate = false,
                         ViewerColorProvider readColors = nullptr,
                         UINT colorChangeMessage = 0,
                         NativeViewerZoom initialZoom = NativeViewerZoom::ShrinkToFit,
                         NativeViewerNavigation navigation = {},
                         ViewerInputPolicyProvider readInputPolicy = nullptr) noexcept;
} // namespace pictview::wic

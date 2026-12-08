// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "precomp.h"

#include "lib\\pvw32dll.h"
#include "renderer.h"
#include "pictview.h"
#include "pictview.rh"
#include "pictview.rh2"
#include "WicNativeViewer.h"
#include "lang\lang.rh"

//****************************************************************************
//
// CStatusBar
//

CStatusBar::CStatusBar(CObjectOrigin origin)
    : CWindow(origin)
{
    HCursor = (HICON)LoadImage(DLLInstance, MAKEINTRESOURCE(IDI_SB_CURSOR), IMAGE_ICON, 16, 16, SalamanderGeneral->GetIconLRFlags());
    HAnchor = (HICON)LoadImage(DLLInstance, MAKEINTRESOURCE(IDI_SB_ANCHOR), IMAGE_ICON, 16, 16, SalamanderGeneral->GetIconLRFlags());
    HSize = (HICON)LoadImage(DLLInstance, MAKEINTRESOURCE(IDI_SB_SIZE), IMAGE_ICON, 16, 16, SalamanderGeneral->GetIconLRFlags());
    HPipette = (HICON)LoadImage(DLLInstance, MAKEINTRESOURCE(IDI_SB_PIPETTE), IMAGE_ICON, 16, 16, SalamanderGeneral->GetIconLRFlags());
    hProgBar = NULL;
}

CStatusBar::~CStatusBar()
{
    DestroyIcon(HCursor);
    DestroyIcon(HAnchor);
    DestroyIcon(HSize);
    DestroyIcon(HPipette);
    if (hProgBar)
    {
        DestroyWindow(hProgBar);
    }
}

#define ICON_MARGIN 32 // space for the icon and margins

void CViewerWindow::SetupStatusBarItems()
{
    if (StatusBar == NULL)
        return;
    HWND hStatusBar = StatusBar->HWindow;

    HFONT hFont = (HFONT)SendMessage(hStatusBar, WM_GETFONT, 0, 0);

    // measure the widths of the items
    int whSize, rgbSize;
    SIZE sz;
    HDC hDC = GetDC(hStatusBar);
    HFONT hOldFont = (HFONT)SelectObject(hDC, hFont);
    TCHAR buff[255];
    _stprintf(buff, LoadStr(IDS_SB_WH), Renderer.pvii.Width, Renderer.pvii.Height);
    GetTextExtentPoint32(hDC, buff, (int)_tcslen(buff), &sz);
    whSize = sz.cx + ICON_MARGIN;
    _stprintf(buff, LoadStr(IDS_SB_RGB), 255, 255, 255);
    GetTextExtentPoint32(hDC, buff, (int)_tcslen(buff), &sz);
    rgbSize = max(whSize, sz.cx) + ICON_MARGIN + 10; // the bottom-right corner overwrites us
    SelectObject(hDC, hOldFont);
    ReleaseDC(hStatusBar, hDC);

    RECT r;
    GetClientRect(hStatusBar, &r);
    int width = r.right - r.left;

    // 0: text
    // 1: cursor
    // 2: size
    // 3: anchor/rgb
    INT parts[4];
    parts[3] = -1;
    parts[2] = width - rgbSize;
    parts[1] = parts[2] - whSize;
    parts[0] = parts[1] - whSize;
    SendMessage(hStatusBar, SB_SETPARTS, 4, (LPARAM)&parts);
}

void SafeSetStatusBarText(HWND hStatusBar, int part, LPCTSTR text)
{
    // if there is already text in the status bar, do not blink unnecessarily
    TCHAR buff[500];
    const LRESULT length = SendMessage(hStatusBar, SB_GETTEXTLENGTH, part & 0xff, 0);
    buff[0] = 0;
    const bool fits = LOWORD(length) < SizeOf(buff);
    const LRESULT ret = fits ? SendMessage(hStatusBar, SB_GETTEXT, part & 0xff, (LPARAM)buff) : 0;
    if (!fits || _tcscmp(buff, text) != 0 || HIWORD(ret) != (part & 0xffffff00))
    {
        lstrcpyn(buff, text, 500);
        SendMessage(hStatusBar, SB_SETTEXT, part, (LPARAM)buff);
    }
}

void SafeSetStatusBarIcon(HWND hStatusBar, int part, HICON hIcon)
{
    // if there is already an icon in the status bar, do not blink unnecessarily
    HICON hOldIcon = (HICON)SendMessage(hStatusBar, SB_GETICON, part, 0);
    if (hOldIcon != hIcon)
        SendMessage(hStatusBar, SB_SETICON, part, (LPARAM)hIcon);
}

// The WIC viewer uses the same native status control, resource icons,
// localized text and four fields as the original renderer.
HWND CreateWicStatusBar(HWND owner, void** context) noexcept
{
    if (!context)
        return nullptr;
    *context = nullptr;
    CStatusBar* bar = nullptr;
    try
    {
        bar = new CStatusBar(ooStatic);
        HWND hwnd = bar->CreateEx(0, STATUSCLASSNAME, _T(""),
            WS_CHILD | WS_CLIPSIBLINGS, 0, 0, 0, 0, owner, nullptr, DLLInstance, bar);
        if (!hwnd || !bar->HWindow)
        {
            if (hwnd) DestroyWindow(hwnd);
            delete bar;
            return nullptr;
        }
        *context = bar;
        return hwnd;
    }
    catch (...)
    {
        if (bar && bar->HWindow) DestroyWindow(bar->HWindow);
        delete bar;
        return nullptr;
    }
}

void ReleaseWicStatusBar(void* context) noexcept
{
    auto* bar = static_cast<CStatusBar*>(context);
    if (!bar)
        return;
    if (bar->HWindow && IsWindow(bar->HWindow))
        DestroyWindow(bar->HWindow);
    delete bar;
}

void UpdateWicStatusBar(void* context, const pictview::wic::NativeViewerStatus& status) noexcept
{
    using pictview::wic::NativeViewerStatusTool;
    auto* bar = static_cast<CStatusBar*>(context);
    if (!bar || !bar->HWindow || !IsWindow(bar->HWindow))
        return;
    HWND hwnd = bar->HWindow;
    TCHAR sizeText[255]{}, rgbText[255]{}, cursorText[255]{}, anchorText[255]{};
    _sntprintf_s(sizeText, _TRUNCATE, LoadStr(IDS_SB_WH), static_cast<int>(status.width), static_cast<int>(status.height));
    if (status.cursorValid)
    {
        _sntprintf_s(cursorText, _TRUNCATE, LoadStr(IDS_SB_XY), static_cast<int>(status.cursor.x), static_cast<int>(status.cursor.y));
        _sntprintf_s(rgbText, _TRUNCATE, LoadStr(IDS_SB_RGB),
                     GetRValue(status.color), GetGValue(status.color), GetBValue(status.color));
    }
    else
        rgbText[0] = 0;
    if (status.anchorValid)
        _sntprintf_s(anchorText, _TRUNCATE, LoadStr(IDS_SB_XY), static_cast<int>(status.anchor.x), static_cast<int>(status.anchor.y));

    // Preserve the original icon margins, reserving room for full source
    // coordinates even if the pointer currently lies outside the image.
    RECT client{};
    GetClientRect(hwnd, &client);
    TCHAR maxText[255]{}, maxCursor[255]{}, maxRgb[255]{};
    _sntprintf_s(maxText, _TRUNCATE, LoadStr(IDS_SB_WH), static_cast<int>(status.imageWidth), static_cast<int>(status.imageHeight));
    _sntprintf_s(maxCursor, _TRUNCATE, LoadStr(IDS_SB_XY), static_cast<int>(status.imageWidth), static_cast<int>(status.imageHeight));
    _sntprintf_s(maxRgb, _TRUNCATE, LoadStr(IDS_SB_RGB), 255, 255, 255);
    int wh = ICON_MARGIN, rgb = ICON_MARGIN + 10;
    if (HDC dc = GetDC(hwnd))
    {
        HFONT font = reinterpret_cast<HFONT>(SendMessage(hwnd, WM_GETFONT, 0, 0));
        HGDIOBJ previous = font ? SelectObject(dc, font) : nullptr;
        SIZE extent{};
        if (GetTextExtentPoint32(dc, maxText, static_cast<int>(_tcslen(maxText)), &extent))
            wh += extent.cx;
        if (GetTextExtentPoint32(dc, maxCursor, static_cast<int>(_tcslen(maxCursor)), &extent))
            wh = (std::max)(wh, static_cast<int>(extent.cx) + ICON_MARGIN);
        if (GetTextExtentPoint32(dc, maxRgb, static_cast<int>(_tcslen(maxRgb)), &extent))
            rgb += extent.cx;
        rgb = (std::max)(rgb, wh + 10);
        if (previous && previous != HGDI_ERROR) SelectObject(dc, previous);
        ReleaseDC(hwnd, dc);
    }
    INT parts[4]{};
    parts[3] = -1;
    parts[2] = (std::max)(0, static_cast<int>(client.right) - rgb);
    parts[1] = (std::max)(0, parts[2] - wh);
    parts[0] = (std::max)(0, parts[1] - wh);
    INT current[4]{};
    if (SendMessage(hwnd, SB_GETPARTS, 4, reinterpret_cast<LPARAM>(current)) != 4 ||
        memcmp(parts, current, sizeof(parts)) != 0)
        SendMessage(hwnd, SB_SETPARTS, 4, reinterpret_cast<LPARAM>(parts));

    const int tip = status.tool == NativeViewerStatusTool::Select ? IDS_SB_CAGE :
                    status.tool == NativeViewerStatusTool::Zoom ? IDS_SB_ZOOM :
                    status.tool == NativeViewerStatusTool::Hand ? IDS_SB_HAND : 0;
    SafeSetStatusBarText(hwnd, 0 | SBT_NOBORDERS, tip ? LoadStr(tip) : _T(""));
    SafeSetStatusBarIcon(hwnd, 1, bar->HCursor);
    SafeSetStatusBarText(hwnd, 1, cursorText);
    SafeSetStatusBarIcon(hwnd, 2, bar->HSize);
    SafeSetStatusBarText(hwnd, 2, sizeText);
    SafeSetStatusBarIcon(hwnd, 3, status.anchorValid ? bar->HAnchor : bar->HPipette);
    SafeSetStatusBarText(hwnd, 3, status.anchorValid ? anchorText : rgbText);
}

void CViewerWindow::SetStatusBarTexts(int ID)
{
    if (StatusBar == NULL)
        return;
    HWND hStatusBar = StatusBar->HWindow;

    TCHAR buff[255];

    int imageWidth = Renderer.pvii.Width;
    int imageHeight = Renderer.pvii.Height;

    // tip
    buff[0] = 0;
    if (ID)
    {
        _tcscpy(buff, LoadStr(ID));
    }
    else
    {
        if (Renderer.CurrTool == RT_SELECT)
            _tcscpy(buff, LoadStr(IDS_SB_CAGE));
        if (Renderer.CurrTool == RT_ZOOM)
            _tcscpy(buff, LoadStr(IDS_SB_ZOOM));
        if (Renderer.CurrTool == RT_HAND)
            _tcscpy(buff, LoadStr(IDS_SB_HAND));
    }
    SafeSetStatusBarText(hStatusBar, 0 | SBT_NOBORDERS, buff);

    // cursor
    SafeSetStatusBarIcon(hStatusBar, 1, StatusBar->HCursor);
    DWORD newMousePos = GetMessagePos();
    POINT pt;
    pt.x = GET_X_LPARAM(newMousePos);
    pt.y = GET_Y_LPARAM(newMousePos);
    ScreenToClient(Renderer.HWindow, &pt);
    POINT clientPt = pt;
    BOOL validCursor = FALSE;

    if (Renderer.ImageLoaded)
    {
        Renderer.ClientToPicture(&pt); // convert pt into image coordinates
        if (pt.x >= 0 && pt.x < imageWidth && pt.y >= 0 && pt.y < imageHeight)
            validCursor = TRUE;
        if (validCursor)
            _stprintf(buff, LoadStr(IDS_SB_XY), pt.x, pt.y);
        else
            buff[0] = 0;
        SafeSetStatusBarText(hStatusBar, 1, buff);
    }

    // size
    SafeSetStatusBarIcon(hStatusBar, 2, StatusBar->HSize);
    int sizeWidth, sizeHeight;
    if (IsCageValid(&Renderer.TmpCageRect))
    {
        // the dragged cage has priority
        sizeWidth = abs(Renderer.TmpCageRect.right - Renderer.TmpCageRect.left) + 1;
        sizeHeight = abs(Renderer.TmpCageRect.bottom - Renderer.TmpCageRect.top) + 1;
    }
    else if (IsCageValid(&Renderer.SelectRect))
    {
        // otherwise an existing selection
        sizeWidth = abs(Renderer.SelectRect.right - Renderer.SelectRect.left) + 1;
        sizeHeight = abs(Renderer.SelectRect.bottom - Renderer.SelectRect.top) + 1;
    }
    else
    {
        // otherwise the image size
        sizeWidth = imageWidth;
        sizeHeight = imageHeight;
    }
    _stprintf(buff, LoadStr(IDS_SB_WH), sizeWidth, sizeHeight);
    SafeSetStatusBarText(hStatusBar, 2, buff);

    // anchor
    if (IsCageValid(&Renderer.TmpCageRect))
    {
        SafeSetStatusBarIcon(hStatusBar, 3, StatusBar->HAnchor);
        _stprintf(buff, LoadStr(IDS_SB_XY), Renderer.TmpCageRect.left, Renderer.TmpCageRect.top);
        SafeSetStatusBarText(hStatusBar, 3, buff);
    }
    else
    {
        SafeSetStatusBarIcon(hStatusBar, 3, StatusBar->HPipette);
        if (validCursor)
        {
            int ind;
            RGBQUAD rgb;

            Renderer.ClientToPicture(&clientPt);
            Renderer.GetRGBAtCursor(clientPt.x, clientPt.y, &rgb, &ind);
            _stprintf(buff, LoadStr(IDS_SB_RGB), rgb.rgbRed, rgb.rgbGreen, rgb.rgbBlue);
        }
        else
            buff[0] = 0;
    }
    SafeSetStatusBarText(hStatusBar, 3, buff);
}

void CViewerWindow::InitProgressBar()
{
    RECT r;

    if (StatusBar == NULL)
    {
        return;
    }
    SendMessage(StatusBar->HWindow, SB_GETRECT, 1, (LPARAM)&r);
    StatusBar->hProgBar = CreateWindowEx(0, PROGRESS_CLASS, NULL,
                                         PBS_SMOOTH | WS_CHILD | WS_VISIBLE, r.left, r.top,
                                         r.right - r.left, r.bottom - r.top,
                                         StatusBar->HWindow, NULL, DLLInstance, NULL);

    SendMessage(StatusBar->hProgBar, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
    SendMessage(StatusBar->hProgBar, PBM_SETPOS, 0, 0);
}

void CViewerWindow::KillProgressBar()
{
    if (StatusBar == NULL)
    {
        return;
    }
    if (StatusBar->hProgBar)
    {
        DestroyWindow(StatusBar->hProgBar);
        StatusBar->hProgBar = NULL;
    }
}

void CViewerWindow::SetProgress(int done)
{
    if (StatusBar && StatusBar->hProgBar)
    {
        SendMessage(StatusBar->hProgBar, PBM_SETPOS, done, 0);
    }
}

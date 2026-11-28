// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "precomp.h"

HIMAGELIST HSymbolsImageList = NULL;
char DirText[100];

CPreviewWindow::CPreviewWindow(CRenamerDialog* renamerDialog)
    : RenamerOptions(renamerDialog->RenamerOptions),
      Renamer(renamerDialog->RootW, renamerDialog->RootLen),
      Root(renamerDialog->RootW),
      RootLen(renamerDialog->RootLen),
      SourceFiles(renamerDialog->SourceFiles),
      SourceFilesValid(renamerDialog->SourceFilesValid)
{
    CALL_STACK_MESSAGE1("CPreviewWindow::CPreviewWindow()");
    RenamerDialog = renamerDialog;
    TransferError = FALSE;
    Dirty = FALSE;
    Renamer.SetOptions(&RenamerOptions);
    CachedItem = -1;
    Static = 0;
    State = -1;
}

CPreviewWindow::~CPreviewWindow()
{
    CALL_STACK_MESSAGE1("CPreviewWindow::~CPreviewWindow()");
}

BOOL CPreviewWindow::InitColumns()
{
    CALL_STACK_MESSAGE1("CPreviewWindow::InitColumns()");

    LV_COLUMN lvc;
    int header[] =
        {IDS_ORIGNAME_COLUMN, IDS_NEWNAME_COLUMN, IDS_SIZE_COLUMN, IDS_DATE_COLUMN,
         IDS_TIME_COLUMN, IDS_PATH_COLUMN, -1};

    lvc.mask = LVCF_FMT | LVCF_TEXT | LVCF_SUBITEM;
    lvc.fmt = LVCFMT_LEFT;
    int i;
    for (i = 0; header[i] != -1; i++) // create the columns
    {
        lvc.pszText = (LPSTR)LoadStr(header[i]);
        lvc.iSubItem = i;
        if (i == 2)
            lvc.fmt = LVCFMT_RIGHT;
        if (i == 5)
            lvc.fmt = LVCFMT_LEFT;
        if (ListView_InsertColumn(HWindow, i, &lvc) == -1)
            return FALSE;
    }

    RECT r;
    GetClientRect(HWindow, &r);
    DWORD cx = r.right - r.left + (1 ? -1 : 1);
    ListView_SetColumnWidth(HWindow, CI_TIME, ListView_GetStringWidth(HWindow, "00:00:00") + 20);
    ListView_SetColumnWidth(HWindow, CI_DATE, ListView_GetStringWidth(HWindow, "00.00.0000") + 20);
    ListView_SetColumnWidth(HWindow, CI_SIZE, ListView_GetStringWidth(HWindow, "000000") + 20);

    cx -= ListView_GetColumnWidth(HWindow, CI_TIME) + ListView_GetColumnWidth(HWindow, CI_DATE) +
          ListView_GetColumnWidth(HWindow, CI_SIZE) + GetSystemMetrics(SM_CXHSCROLL) - 1;

    ListView_SetColumnWidth(HWindow, CI_OLDNAME, cx / 3);
    ListView_SetColumnWidth(HWindow, CI_NEWNAME, cx / 3);

    cx -= ListView_GetColumnWidth(HWindow, CI_OLDNAME) +
          ListView_GetColumnWidth(HWindow, CI_NEWNAME);

    ListView_SetColumnWidth(HWindow, CI_PATH, cx);

    ListView_SetImageList(HWindow, HSymbolsImageList, LVSIL_SMALL);

    return TRUE;
}

void CPreviewWindow::Update(BOOL force)
{
    CALL_STACK_MESSAGE2("CPreviewWindow::Update(%d)", force);
    if (!Dirty && !force)
        return;

    if (RenamerDialog->TransferForPreview())
    {
        TransferError = FALSE;
        Renamer.SetOptions(&RenamerOptions);
    }
    else
        TransferError = TRUE;
    if (RenamerDialog->ManualMode && !RenamerDialog->ManualText.Capture(RenamerDialog->ManualEdit.HWindow))
        TransferError = TRUE;

    CachedItem = -1;

    RECT cl;
    GetClientRect(HWindow, &cl);

    RECT hr;
    GetWindowRect(ListView_GetHeader(HWindow), &hr);

    cl.top += hr.bottom - hr.top;
    if (!force)
    {
        cl.left = ListView_GetColumnWidth(HWindow, 0);
        cl.right = cl.left + ListView_GetColumnWidth(HWindow, 1);
        cl.left = 0; // so the icon is redrawn as well
    }

    InvalidateRect(HWindow, &cl, FALSE);

    // ListView_RedrawItems(HWindow, 0, SourceFiles.Count - 1);

    UpdateWindow(HWindow);
    Dirty = FALSE;
}

void CPreviewWindow::GetDispInfo(LV_DISPINFO* info)
{
    auto& item = info->item;
    if (item.iItem < 0 || item.iItem >= SourceFiles.Count) return;
    const WCHAR* text = GetItemTextW(item.iItem, item.iSubItem);
    if (item.mask & LVIF_IMAGE)
    {
        GetItemTextW(item.iItem, CI_NEWNAME);
        item.iImage = !NewNameValid ? ILS_WARNING : SourceFiles[item.iItem]->IsDir ? ILS_DIRECTORY : ILS_FILE;
    }
    if (item.mask & LVIF_TEXT)
    {
        const int bytes = WideCharToMultiByte(CP_ACP, 0, text, -1, NULL, 0, NULL, NULL);
        static char empty[] = "";
        item.pszText = empty;
        if (bytes > 0 && AnsiText.Reserve(bytes) &&
            WideCharToMultiByte(CP_ACP, 0, text, -1, AnsiText.Get(), bytes, NULL, NULL) == bytes)
            item.pszText = AnsiText.Get();
    }
}

void CPreviewWindow::GetDispInfoW(NMLVDISPINFOW* info)
{
    auto& request = info->item;
    const bool inRange = request.iItem >= 0 && request.iItem < SourceFiles.Count;
    if (request.mask & LVIF_IMAGE)
    {
        if (inRange && CachedItem != request.iItem)
            GetItemTextW(request.iItem, CI_NEWNAME);
        request.iImage = inRange && !NewNameValid ? ILS_WARNING :
            (inRange && SourceFiles[request.iItem]->IsDir ? ILS_DIRECTORY : ILS_FILE);
    }
    if (!(request.mask & LVIF_TEXT))
        return;

    static WCHAR empty[] = L"";
    const WCHAR* text = empty;
    if (inRange)
    {
        text = GetItemTextW(request.iItem, request.iSubItem);
    }
    if (request.pszText && request.pszText != LPSTR_TEXTCALLBACKW && request.cchTextMax > 0)
    {
        size_t count = wcslen(text);
        const size_t limit = static_cast<size_t>(request.cchTextMax - 1);
        if (count > limit)
        {
            count = limit;
            if (count && text[count - 1] >= 0xD800 && text[count - 1] <= 0xDBFF)
                --count; // do not leave half a surrogate pair in the display buffer
        }
        memmove(request.pszText, text, count * sizeof(WCHAR));
        request.pszText[count] = 0;
    }
    else
        request.pszText = const_cast<WCHAR*>(text);
}

const WCHAR* CPreviewWindow::GetItemTextW(int index, int subItem)
{
    
    CSourceFile* item = SourceFiles[index];
    static WCHAR emptyBuffer[] = L"";
    const WCHAR* ret = emptyBuffer;
    switch (subItem)
    {
    case CI_OLDNAME:
        switch (RenamerOptions.Spec)
        {
        case rsFileName:
            ret = item->NameW();
            break;
        case rsRelativePath:
            ret = RenamerWide::StripRoot(item->FullNameW.c_str(), RootLen);
            break;
        case rsFullPath:
            ret = item->FullNameW.c_str();
            break;
        }
        break;

    case CI_NEWNAME:
        if (CachedItem != index)
        {
            NewNameValid = FALSE;
            if (RenamerDialog->ManualMode)
            {
                TBuffer<WCHAR> line;
                const int l = TransferError ? -1 : RenamerDialog->ManualText.CopyLine(index, line);
                if (l >= 0)
                {
                    wmemcpy(NewNameCache, line.Get(), l + 1);
                    NewNameValid = ValidateFileName(NewNameCache, l, RenamerOptions.Spec, NULL, NULL);
                }
                else wcscpy(NewNameCache, L"<Invalid rename list>");
            }
            else
            {
                if (TransferError)
                    wcscpy(NewNameCache, RenamerWide::FromAnsi(LoadStr(IDS_TRANSFERERROR)).c_str());
                else
                {
                    if (Renamer.IsGood())
                    {
                        int l = Renamer.Rename(item, index, NewNameCache, FALSE);
                        if (l < 0)
                        {
                            RenamerWide::SalPrintf(NewNameCache, 32768, RenamerWide::FromAnsi(LoadStr(IDS_GENERICERR)).c_str(), RenamerWide::FromAnsi(LoadStr(IDS_EXP_SMALLBUFFER)).c_str());
                        }
                        else
                        {
                            NewNameValid = ValidateFileName(NewNameCache, l, RenamerOptions.Spec, NULL, NULL);
                        }
                    }
                    else
                    {
                        int error, errorPos1, errorPos2;
                        RenamerWide::CRenamerErrorType errorType;
                        Renamer.GetError(error, errorPos1, errorPos2, errorType);
                        int et;
                        switch (errorType)
                        {
                        case RenamerWide::retNewName:
                            et = IDS_NEWNAMEERR;
                            break;
                        case RenamerWide::retBMSearch:
                            et = IDS_BMERR;
                            break;
                        case RenamerWide::retRegExp:
                            et = IDS_REGEXPERR;
                            break;
                        case RenamerWide::retReplacePattern:
                            et = IDS_REPLACEERR;
                            break;
                        default:
                            et = IDS_GENERICERR;
                            break;
                        }
                        RenamerWide::SalPrintf(NewNameCache, 32768, RenamerWide::FromAnsi(LoadStr(et)).c_str(), RenamerWide::FromAnsi(LoadStr(error)).c_str());
                    }
                }
            }
            CachedItem = index;
        }
        ret = NewNameCache;
        break;

    case CI_PATH:
        switch (RenamerOptions.Spec)
        {
        case rsFileName:
        {
            wcsncpy_s(TextBuffer, item->FullNameW.c_str(), _TRUNCATE);
            if (item->FullNameW.size() < _countof(TextBuffer) ||
                wcschr(item->FullNameW.c_str() + _countof(TextBuffer) - 1, L'\\') == NULL)
            {
                RenamerWide::CutDirectory(TextBuffer);
            }
            ret = TextBuffer;
            break;
        }
        case rsRelativePath:
            ret = Root.c_str();
            break;
        case rsFullPath:
            break;
        }
        break;

    case CI_SIZE:
    {
        if (item->IsDir)
        {
            wcscpy(TextBuffer, RenamerWide::FromAnsi(DirText).c_str());
            ret = TextBuffer;
        }
        else
        {
            char number[100];
            SG->NumberToStr(number, item->Size);
            wcscpy(TextBuffer, RenamerWide::FromAnsi(number).c_str());
            ret = TextBuffer;
        }
        break;
    }

    case CI_DATE:
    {
        // TODO: what time do we get from Salamander? what time do we get from FindXXFile?
        SYSTEMTIME st;
        FileTimeToSystemTime(&item->LastWrite, &st);
        if (!GetDateFormatW(LOCALE_USER_DEFAULT, DATE_SHORTDATE, &st, NULL, TextBuffer, 100))
            RenamerWide::SalPrintf(TextBuffer, 100, L"%u.%u.%u", st.wDay, st.wMonth, st.wYear);
        ret = TextBuffer;
        break;
    }

    case CI_TIME:
    {
        SYSTEMTIME st;
        FileTimeToSystemTime(&item->LastWrite, &st);
        if (!GetTimeFormatW(LOCALE_USER_DEFAULT, 0, &st, NULL, TextBuffer, 100))
            RenamerWide::SalPrintf(TextBuffer, 100, L"%d:%d:%d", st.wHour, st.wMinute, st.wSecond);
        ret = TextBuffer;
        break;
    }
    }

    return ret;
}

BOOL CPreviewWindow::CustomDraw(LPNMLVCUSTOMDRAW cd, LRESULT& result)
{
    CALL_STACK_MESSAGE_NONE
    int item = (int)cd->nmcd.dwItemSpec; // x64 - dwItemSpec: The item number
    int subItem = cd->iSubItem;

    switch (cd->nmcd.dwDrawStage)
    {
    case CDDS_PREPAINT:
    {
        result = CDRF_NOTIFYITEMDRAW;
        return TRUE;
    }

    case CDDS_ITEMPREPAINT:
    {
        // request sending the CDDS_ITEMPREPAINT | CDDS_SUBITEM notification
        result = CDRF_NOTIFYSUBITEMDRAW;
        return TRUE;
    }

    case (CDDS_ITEMPREPAINT | CDDS_SUBITEM):
    {
        if (item >= SourceFiles.Count)
        {
            // we encountered two crashes when the number of elements in the SourceFiles array equaled 1 and item 1 was about to be drawn
            // the comment from one of the crashes is:
            // 5ADF745CD736D5EC-AS30B1PB87X64-120909-215934-A8CF45D9.7Z / mkolka@gmail.com
            // Mass renaming of files with detected duplicate files.
            // unfortunately I could not track down or reproduce the problem, so I simply handle this situation to avoid crashes
            TRACE_E("CPreviewWindow::CustomDraw() item=" << item << " Count=" << SourceFiles.Count);
            break;
        }

        if (subItem == CI_NEWNAME &&
            wcscmp(GetItemTextW(item, CI_OLDNAME), GetItemTextW(item, CI_NEWNAME)) == 0)
            cd->clrText = GetSysColor(COLOR_GRAYTEXT);
        else
            cd->clrText = GetSysColor(COLOR_WINDOWTEXT);
        result = CDRF_NEWFONT;
        return TRUE;
    }
    }

    return FALSE;
}

int CPreviewWindow::CompareFunc(CSourceFile* f1, CSourceFile* f2, int sortBy)
{
    CALL_STACK_MESSAGE2("CPreviewWindow::CompareFunc(, , %d)", sortBy);
    int res;
    int next = 0, sortByIndex;
    static int sortKeys[] = {CI_OLDNAME, CI_PATH, CI_SIZE, CI_TIME};
    switch (sortBy)
    {
    case CI_OLDNAME:
        next = 0;
        break;
    case CI_NEWNAME:
        next = 0;
        break;
    case CI_SIZE:
        next = 2;
        break;
    case CI_DATE:
        next = 3;
        break;
    case CI_TIME:
        next = 3;
        break;
    case CI_PATH:
        next = 1;
        break;
    }
    sortByIndex = next;
    do
    {
        switch (sortKeys[next])
        {
        case CI_OLDNAME:
        {
            if (f1->IsDir == f2->IsDir)
            {
                switch (RenamerOptions.Spec)
                {
                case rsFileName:
                    res = RenamerWide::CompareNames(f1->NameW(), wcslen(f1->NameW()), f2->NameW(), wcslen(f2->NameW()), TRUE);
                    if (!res)
                        res = RenamerWide::CompareNames(f1->NameW(), wcslen(f1->NameW()), f2->NameW(), wcslen(f2->NameW()), FALSE);
                    break;

                case rsFullPath:
                case rsRelativePath:
                    res = RenamerWide::CompareNames(f1->FullNameW.c_str(), f1->FullNameW.size(), f2->FullNameW.c_str(), f2->FullNameW.size(), TRUE);
                    if (!res)
                        res = RenamerWide::CompareNames(f1->FullNameW.c_str(), f1->FullNameW.size(), f2->FullNameW.c_str(), f2->FullNameW.size(), FALSE);
                    break;
                }
            }
            else
                res = f1->IsDir ? -1 : 1;
            break;
        }

        case CI_PATH:
        {
            switch (RenamerOptions.Spec)
            {
            case rsFileName:
            {
                res = RenamerWide::CompareNames(f1->FullNameW.c_str(), f1->NameOffsetW, f2->FullNameW.c_str(), f2->NameOffsetW, TRUE);
                if (!res)
                    res = RenamerWide::CompareNames(f1->FullNameW.c_str(), f1->NameOffsetW, f2->FullNameW.c_str(), f2->NameOffsetW, FALSE);
                break;
            }
            case rsRelativePath:
            case rsFullPath:
                res = 0;
                break;
            }
            break;
        }

        case CI_SIZE:
        {
            if (f1->IsDir == f2->IsDir)
            {
                if (f1->IsDir)
                    res = 0;
                else
                {
                    if (f1->Size < f2->Size)
                        res = -1;
                    else
                    {
                        if (f1->Size == f2->Size)
                            res = 0;
                        else
                            res = 1;
                    }
                }
            }
            else
                res = f1->IsDir ? -1 : 1;

            break;
        }

        case CI_TIME:
        {
            if (f1->IsDir == f2->IsDir)
                res = CompareFileTime(&f1->LastWrite, &f2->LastWrite);
            else
                res = f1->IsDir ? -1 : 1;
            break;
        }
        }
        if (next == sortByIndex)
        {
            if (sortByIndex != 0)
                next = 0;
            else
                next = 1;
        }
        else if (next + 1 != sortByIndex)
            next++;
        else
            next += 2;
    } while (res == 0 && next < 4);

    return res;
}

void CPreviewWindow::QuickSort(int left, int right, int sortBy)
{
    CALL_STACK_MESSAGE4("CFoundFilesListView::QuickSort(%d, %d, %d)", left,
                        right, sortBy);

LABEL_QuickSort:

    int i = left, j = right;
    CSourceFile* pivot = SourceFiles[(i + j) / 2];

    do
    {
        while (CompareFunc(SourceFiles[i], pivot, sortBy) < 0 && i < right)
            i++;
        while (CompareFunc(pivot, SourceFiles[j], sortBy) < 0 && j > left)
            j--;

        if (i <= j)
        {
            CSourceFile* swap = SourceFiles[i];
            SourceFiles[i] = SourceFiles[j];
            SourceFiles[j] = swap;
            i++;
            j--;
        }
    } while (i <= j);

    // we replaced the following "nice" code with code that is much more stack friendly (maximum log(N) recursion depth)
    //  if (left < j) QuickSort(left, j, sortBy);
    //  if (i < right) QuickSort(i, right, sortBy);

    if (left < j)
    {
        if (i < right)
        {
            if (j - left < right - i) // we need to sort both "halves", so we recurse into the smaller one and handle the other via "goto"
            {
                QuickSort(left, j, sortBy);
                left = i;
                goto LABEL_QuickSort;
            }
            else
            {
                QuickSort(i, right, sortBy);
                right = j;
                goto LABEL_QuickSort;
            }
        }
        else
        {
            right = j;
            goto LABEL_QuickSort;
        }
    }
    else
    {
        if (i < right)
        {
            left = i;
            goto LABEL_QuickSort;
        }
    }
}

void CPreviewWindow::SortItems(int sortBy)
{
    CALL_STACK_MESSAGE2("CPreviewWindow::SortItems(%d)", sortBy);

    HCURSOR hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));

    if (SourceFiles.Count > 0)
    {
        // store the position of the selected item
        // int focusIndex = ListView_GetNextItem(HWindow, -1, LVNI_FOCUSED);

        // sort the array by the requested criterion
        QuickSort(0, SourceFiles.Count - 1, sortBy);

        // restore the selection
        // if (focusIndex != -1) ListView_EnsureVisible(HWindow, focusIndex, FALSE);
        Update(TRUE);
    }

    SetCursor(hCursor);
}

int CPreviewWindow::GetSortCommand(int column)
{
    CALL_STACK_MESSAGE_NONE
    int cmd = 0;
    switch (column)
    {
    case CI_OLDNAME:
        cmd = CMD_SORTOLD;
        break;
    //case CI_NEWNAME: cmd = CMD_SORTOLD; break;
    case CI_SIZE:
        cmd = CMD_SORTSIZE;
        break;
    case CI_DATE:
        cmd = CMD_SORTTIME;
        break;
    case CI_TIME:
        cmd = CMD_SORTTIME;
        break;
    case CI_PATH:
        cmd = CMD_SORTPATH;
        break;
    }
    return cmd;
}

void CPreviewWindow::SetItemCount(int count, DWORD flags, int state)
{
    CALL_STACK_MESSAGE4("CPreviewWindow::SetItemCount(%d, 0x%X, %d)", count,
                        flags, state);

    CachedItem = -1;

    int oldCount = ListView_GetItemCount(HWindow);
    if (oldCount == count) // to avoid unnecessary flicker
    {
        InvalidateRect(HWindow, NULL, FALSE);
        UpdateWindow(HWindow);
    }
    else
        ListView_SetItemCountEx(HWindow, count, flags);

    if (count == 0)
    {
        int message;
        switch (state)
        {
        case 1:
            message = IDS_EMPTYMSG_NOMATCH;
            break;
        case 2:
            message = IDS_EMPTYMSG_BADMASK;
            break;
        case 3:
            message = IDS_EMPTYMSG_GENERATING;
            break;
        case 4:
            message = IDS_EMPTYMSG_ERROR;
            break;
        default:
            message = IDS_EMPTYMSG_DEF;
            break;
        }
        if (!Static)
        {
            RECT hr;
            GetWindowRect(ListView_GetHeader(HWindow), &hr);

            RECT cl;
            GetClientRect(HWindow, &cl);

            Static = ::CreateWindow(
                "Static",
                LoadStr(message),
                SS_LEFT | WS_VISIBLE | WS_CHILD, // style
                4, 4 + hr.bottom - hr.top, cl.right - 4, cl.bottom - (hr.bottom - hr.top) - 4,
                HWindow,
                (HMENU)666,
                DLLInstance,
                NULL);

            HFONT font = (HFONT)SendMessage(HWindow, WM_GETFONT, 0, 0);
            SendMessage(Static, WM_SETFONT, WPARAM(font), 0);
        }
        else
        {
            if (State != state)
                SetWindowText(Static, LoadStr(message));
        }
    }
    else
    {
        if (Static)
        {
            DestroyWindow(Static);
            Static = NULL;
        }
    }
    State = state;
}

LRESULT
CPreviewWindow::WindowProc(UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    CALL_STACK_MESSAGE4("CPreviewWindow::WindowProc(0x%X, 0x%IX, 0x%IX)", uMsg,
                        wParam, lParam);
    switch (uMsg)
    {
    case WM_CTLCOLORSTATIC:
        if (HWND(lParam) == Static)
        {
            SetTextColor((HDC)wParam, GetSysColor(COLOR_WINDOWTEXT));
            return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
        }
        break;

        // case WM_ERASEBKGND:
        // {
        //   if (ListView_GetItemCount(HWindow) > 0)
        //   {
        //     int top = ListView_GetTopIndex(HWindow);

        //     RECT ir;
        //     ListView_GetItemRect(HWindow, top, &ir, LVIR_BOUNDS);

        //     RECT cl;
        //     GetClientRect(HWindow, &cl);
        //     int right = cl.right;
        //     cl.right = ir.left;
        //     FillRect((HDC)wParam, &cl, (HBRUSH) (COLOR_WINDOW+1));

        //     cl.left = ir.right;
        //     cl.right = right;
        //     FillRect((HDC)wParam, &cl, (HBRUSH) (COLOR_WINDOW+1));
        //     return 1;
        //   }
        //   break;
        // }
    }
    return CWindow::WindowProc(uMsg, wParam, lParam);
}

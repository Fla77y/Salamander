// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
// CommentsTranslationProject: TRANSLATED

#include "precomp.h"

#include "7zip.h"
#include "7zclient.h"

#include "7zthreads.h"
#include "dialogs.h"
#include "7zip.rh"
#include "7zip.rh2"
#include "lang\lang.rh"

WNDPROC OldProgressDlgProc;

CSalamanderForOperationsAbstract* SalamanderOperations;

LRESULT CALLBACK SubClassedProgressDlgProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    if (WM_7ZIP == uMsg)
    {
        switch (wParam)
        {
        case WM_7ZIP_PROGRESS:
            if (!SalamanderOperations->ProgressSetSize(*(CQuadWord*)lParam, CQuadWord(-1, -1), TRUE))
            { // Canceled by the user
                SalamanderOperations->ProgressDialogAddText(LoadStr(IDS_CANCELING_OPERATION), FALSE);
                SalamanderOperations->ProgressEnableCancel(FALSE);
                return E_ABORT;
            }
            return S_OK;

        case WM_7ZIP_SETTOTAL:
            SalamanderOperations->ProgressSetTotalSize(*(CQuadWord*)lParam, CQuadWord(-1, -1));
            return S_OK;

        case WM_7ZIP_ADDTEXT:
            SalamanderOperations->ProgressDialogAddText((char*)lParam, TRUE); // Delayed paint to avoid slowdown from frequent refreshes
            return S_OK;

        case WM_7ZIP_CREATEFILE:
        {
            // Ask whether to overwrite existing file
            CCreateFileParams* cfp = (CCreateFileParams*)lParam;

            HANDLE file = SalamanderSafeFile->SafeFileCreate(cfp->FileName, GENERIC_WRITE, FILE_SHARE_READ,
                                                             FILE_ATTRIBUTE_NORMAL, FALSE, hWnd, cfp->Name,
                                                             cfp->FileInfo, cfp->pSilent, TRUE, cfp->pSkip, NULL, 0, NULL, NULL);

            if (file == INVALID_HANDLE_VALUE)
            {
                return 1;
            }
            ::CloseHandle(file);
            return 0;
        }

        case WM_7ZIP_SHOWMBOXEX:
            return SalamanderGeneral->SalMessageBoxEx((MSGBOXEX_PARAMS*)lParam);

        case WM_7ZIP_DIALOGERROR:
        {
            CDialogErrorParams* dep = (CDialogErrorParams*)lParam;

            return SalamanderGeneral->DialogError(hWnd, dep->Flags, dep->FileName,
                                                  dep->Error, LoadStr(IDS_PACK_UPDATE_ERROR));
        }

        case WM_7ZIP_PASSWORD:
        {
            CEnterPasswordDialog dlg(hWnd);
            int res = (int)dlg.Execute();

            if (IDOK == res)
                strcpy((char*)lParam, dlg.GetPassword());
            return res;
        }
        }

        return 0;
    }

    return CallWindowProc(OldProgressDlgProc, hWnd, uMsg, wParam, lParam);
}

//
// worker threads
//

unsigned WINAPI DecompressThreadProcBody(LPVOID lpParameter)
{
    CDecompressParamObject* dpo = (CDecompressParamObject*)lpParameter;

    HRESULT result = (dpo->Archive)->Extract(dpo->FileIndex, dpo->Count, BoolToInt(dpo->Test), dpo->Callback);

    return result;
}

DWORD WINAPI DecompressThreadProc(LPVOID lpParameter)
{
    return SalamanderDebug->CallWithCallStack(DecompressThreadProcBody, lpParameter);
}

HRESULT LaunchAndDo7ZipTask(LPTHREAD_START_ROUTINE threadProc, LPVOID args)
{
    if (OldProgressDlgProc)
        return HRESULT_FROM_WIN32(ERROR_BUSY);
    HWND progressWindow = SalamanderOperations ? SalamanderOperations->ProgressGetHWND() : NULL;
    if (!progressWindow)
        return E_INVALIDARG;

    OldProgressDlgProc = reinterpret_cast<WNDPROC>(GetWindowLongPtr(progressWindow, GWLP_WNDPROC));
    if (!OldProgressDlgProc)
        return HRESULT_FROM_WIN32(ERROR_INVALID_WINDOW_HANDLE);

    SetLastError(ERROR_SUCCESS);
    if (!SetWindowLongPtr(progressWindow, GWLP_WNDPROC,
                          reinterpret_cast<LONG_PTR>(SubClassedProgressDlgProc)))
    {
        const DWORD error = GetLastError();
        if (error != ERROR_SUCCESS)
        {
            OldProgressDlgProc = NULL;
            return HRESULT_FROM_WIN32(error);
        }
    }

    // Always undo the subclass, including CreateThread failure. Otherwise
    // a later operation can capture our own procedure as its predecessor.
    struct ProgressSubclass
    {
        HWND Window;
        ~ProgressSubclass()
        {
            if (IsWindow(Window) &&
                GetWindowLongPtr(Window, GWLP_WNDPROC) ==
                    reinterpret_cast<LONG_PTR>(SubClassedProgressDlgProc))
            {
                SetLastError(ERROR_SUCCESS);
                if (!SetWindowLongPtr(Window, GWLP_WNDPROC,
                                      reinterpret_cast<LONG_PTR>(OldProgressDlgProc)) &&
                    GetLastError() != ERROR_SUCCESS)
                {
                    TRACE_E("Cannot restore 7-Zip progress window procedure");
                    return; // retain the forwarding procedure; refuse another task
                }
            }
            OldProgressDlgProc = NULL;
        }
    } subclass{progressWindow};

    DWORD threadId;
    HANDLE hThread = ::CreateThread(NULL, 0, threadProc, args, 0, &threadId);

    if (!hThread)
    {
        const DWORD error = GetLastError();
        return HRESULT_FROM_WIN32(error ? error : ERROR_GEN_FAILURE);
    }

    for (;;)
    {
        if (WAIT_OBJECT_0 == MsgWaitForMultipleObjects(1, &hThread, FALSE, INFINITE, QS_ALLEVENTS | QS_SENDMESSAGE))
        {
            // Thread exited
            DWORD exitCode = 0;
            const BOOL received = GetExitCodeThread(hThread, &exitCode);
            const DWORD error = received ? ERROR_SUCCESS : GetLastError();
            CloseHandle(hThread);
            return received ? static_cast<HRESULT>(exitCode) :
                              HRESULT_FROM_WIN32(error ? error : ERROR_GEN_FAILURE);
        }

        MSG msg;
        while (PeekMessage(&msg, SalamanderGeneral->GetMainWindowHWND(), 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return S_OK;
}

HRESULT DoDecompress(CSalamanderForOperationsAbstract* salamander, CDecompressParamObject* dpo)
{
    if (OldProgressDlgProc)
        return HRESULT_FROM_WIN32(ERROR_BUSY);
    SalamanderOperations = salamander;
    HRESULT result = LaunchAndDo7ZipTask(DecompressThreadProc, dpo);

    if (result == E_STOPEXTRACTION)
    {
        result = S_OK;
    }
    if ((result != E_ABORT) && (result != S_OK))
    {
        int label = dpo->Test ? IDS_TEST_ERROR : IDS_UNPACK_ERROR;

        if (FAILED(result) && ((FACILITY_WIN32 << 16) == (result & 0x7FFF0000)))
        {
            // LastError encoded as HRESULT
            // Oddly, E_OUTOFMEMORY as 0x8007000EL prints as "Not enough storage is available to complete this operation"
            // even without truncating to 16 bits, while 0x80000002L prints as "Ran out of memory"
            SysError(label, (result == E_OUTOFMEMORY) ? 0x80000002L : (result & 0xFFFF), FALSE);
        }
        else
        {
            Error(label, FALSE, result);
        }
        result = E_ABORT; // Do not display any other dialog
    }
    return result;
}

unsigned WINAPI UpdateThreadProcBody(LPVOID lpParameter)
{
    CUpdateParamObject* upo = (CUpdateParamObject*)lpParameter;

    HRESULT result = (upo->Archive)->UpdateItems(upo->Stream, upo->Count, upo->Callback);

    return result;
}

DWORD WINAPI UpdateThreadProc(LPVOID lpParameter)
{
    return SalamanderDebug->CallWithCallStack(UpdateThreadProcBody, lpParameter);
}

HRESULT DoUpdate(CSalamanderForOperationsAbstract* salamander, CUpdateParamObject* upo)
{
    if (OldProgressDlgProc)
        return HRESULT_FROM_WIN32(ERROR_BUSY);
    SalamanderOperations = salamander;

    return LaunchAndDo7ZipTask(UpdateThreadProc, upo);
}

////////////////////////////////

// AddCallStackObject gets called by our code embedded in 7za.dll

struct AddCallStackObjectParam
{
    unsigned int(__stdcall* StartAddress)(void*);
    LPVOID Parameter;
};

unsigned __stdcall AddCallStackObject(void* param)
{
    AddCallStackObjectParam* p = (AddCallStackObjectParam*)param;
    return SalamanderDebug->CallWithCallStack(p->StartAddress, p->Parameter);
}

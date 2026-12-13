// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
// CommentsTranslationProject: TRANSLATED

#include "precomp.h"

#include "menu.h"
#include "cfgdlg.h"
#include "plugins.h"
#include "fileswnd.h"
#include "stswnd.h"
#include "mainwnd.h"
#include "zip.h"
#include "pack.h"
#include "cache.h"
#include <uxtheme.h>
#include "dialogs.h"
#include "common/win32_plugin_module_path.h"
#include "plugins/shared/spl_unicode.h"
#include "common/unicode_archive_snapshot.h"
#include "common/win32_unicode_panel_name.h"
#include "common/win32_unicode_file_ops.h"
#include "common/win32_owned_directory.h"
#include "common/archive_publication.h"
#include "common/win32_archive_publication.h"
#include "common/win32_archive_recovery.h"
#include <tuple>

CPlugins Plugins;

// global "time" (counter) for obtaining the FS creation "time"
DWORD CPluginFSInterfaceEncapsulation::PluginFSTime = 1; // zero is used as the "uninitialized time"

// ****************************************************************************

int AlreadyInPlugin = 0;

void EnterPlugin()
{
    if (AlreadyInPlugin == 0)
    {
#ifdef _DEBUG
        // verification code for the CSalamanderGeneral::GetMsgBoxParent() method
        // if an error occurs, another window for PluginMsgBoxParent must be added;
        // if the following code is modified, it must also be changed in CSalamanderGeneral::GetMsgBoxParent()
        HWND wnd = PluginProgressDialog != NULL ? PluginProgressDialog : PluginMsgBoxParent;
        if (!IsWindowEnabled(wnd))
        {
            TRACE_E("CSalamanderGeneral::GetMsgBoxParent() will return incorrect value (0x" << wnd << ")!");
        }
#endif // _DEBUG

        AllowChangeDirectory(FALSE); // we do not want the current directory to change automatically
        BeginStopRefresh(TRUE);      // we do not want panels to refresh while a plugin is running
        AlreadyInPlugin = 1;
    }
    else
    {
        //    TRACE_I("Warning! Plugin was entered multiple times.");
        AlreadyInPlugin++;
    }
}

void LeavePlugin()
{
    if (AlreadyInPlugin == 1)
    {
        // precaution to avoid interrupting panel listing after each ESC in the plugin (mainly
        // when closing modal dialogs)
        WaitForESCReleaseBeforeTestingESC = TRUE;

        EndStopRefresh(TRUE, TRUE);
        AllowChangeDirectory(TRUE);
        AlreadyInPlugin = 0;

        if (MainWindow != NULL && MainWindow->NeedToResentDispachChangeNotif &&
            StopRefresh == 0) // if we haven't left stop-refresh mode yet, sending the message is pointless
        {
            MainWindow->NeedToResentDispachChangeNotif = FALSE;

            // post a request to broadcast messages about path changes
            HANDLES(EnterCriticalSection(&TimeCounterSection));
            int t1 = MyTimeCounter++;
            HANDLES(LeaveCriticalSection(&TimeCounterSection));
            PostMessage(MainWindow->HWindow, WM_USER_DISPACHCHANGENOTIF, 0, t1);
        }
    }
    else
    {
        if (AlreadyInPlugin == 0)
            TRACE_E("Unmatched call to LeavePlugin()!");
        else
            AlreadyInPlugin--;
    }
}

//
// ****************************************************************************
// CPluginFSInterfaceEncapsulation
//

BOOL CPluginFSInterfaceEncapsulation::IsFSNameFromSamePluginAsThisFS(const char* fsName, int& fsNameIndex)
{
    CALL_STACK_MESSAGE4("CPluginFSInterfaceEncapsulation::IsFSNameFromSamePluginAsThisFS(%s,) (%s v. %s)",
                        fsName, DLLName, Version);

    return Plugins.AreFSNamesFromSamePlugin(PluginFSName, fsName, fsNameIndex);
}

BOOL CPluginFSInterfaceEncapsulation::IsPathFromThisFS(const char* fsName, const char* fsUserPart)
{
    CALL_STACK_MESSAGE5("CPluginFSInterfaceEncapsulation::IsPathFromThisFS(%s, %s) (%s v. %s)",
                        fsName, fsUserPart, DLLName, Version);

    int fsNameIndex;
    if (IsFSNameFromSamePluginAsThisFS(fsName, fsNameIndex)) // is the FS name from the same plugin?
    {
        return IsOurPath(PluginFSNameIndex, fsNameIndex, fsUserPart); // does the user part match?
    }
    return FALSE; // not our path
}

BOOL CPluginFSInterfaceEncapsulation::ListCurrentPath(CSalamanderDirectoryAbstract* dir,
                                                      CPluginDataInterfaceAbstract*& pluginData,
                                                      int& iconsType, BOOL forceRefresh)
{
    CALL_STACK_MESSAGE4("CPluginFSInterfaceEncapsulation::ListCurrentPath(, , , %d) (%s v. %s)",
                        forceRefresh, DLLName, Version);
    EnterPlugin();
    //TRACE_I("list path: begin");
    BOOL r = Interface->ListCurrentPath(dir, pluginData, iconsType, forceRefresh);
    //TRACE_I("list path: end");
#ifdef _DEBUG
    if (r && pluginData != NULL) // increment OpenedPDCounter
    {
        CPluginData* data = Plugins.GetPluginData(Iface);
        if (data != NULL)
            data->OpenedPDCounter++;
        else
            TRACE_E("Unexpected situation in CPluginFSInterfaceEncapsulation::ListCurrentPath()");
    }
#endif // _DEBUG
    CALL_STACK_MESSAGE1("CPluginFSInterface::GetSupportedServices()");
    SupportedServices = Interface->GetSupportedServices();
    LeavePlugin();
    return r;
}

BOOL CPluginFSInterfaceEncapsulation::GetChangeDriveOrDisconnectItem(const char* fsName, char*& title,
                                                                     HICON& icon, BOOL& destroyIcon)
{
    CALL_STACK_MESSAGE4("CPluginFSInterfaceEncapsulation::GetChangeDriveOrDisconnectItem(%s, , ,) (%s v. %s)",
                        fsName, DLLName, Version);
    if (IsServiceSupported(FS_SERVICE_GETCHANGEDRIVEORDISCONNECTITEM))
    {
        EnterPlugin();
        BOOL r = Interface->GetChangeDriveOrDisconnectItem(fsName, title, icon, destroyIcon);
        if (r && icon != NULL && destroyIcon) // add the handle for 'icon' to HANDLES
            HANDLES_ADD(__htIcon, __hoLoadImage, icon);
        LeavePlugin();
        return r;
    }
    else
        return FALSE;
}

HICON
CPluginFSInterfaceEncapsulation::GetFSIcon(BOOL& destroyIcon)
{
    CALL_STACK_MESSAGE3("CPluginFSInterfaceEncapsulation::GetFSIcon() (%s v. %s)",
                        DLLName, Version);
    if (IsServiceSupported(FS_SERVICE_GETFSICON))
    {
        EnterPlugin();
        HICON r = Interface->GetFSIcon(destroyIcon);
        if (r != NULL && destroyIcon) // add the handle of the returned icon to HANDLES
            HANDLES_ADD(__htIcon, __hoLoadImage, r);
        LeavePlugin();
        return r;
    }
    else
        return NULL;
}

//
// ****************************************************************************
// CPluginInterfaceEncapsulation
//

void CPluginInterfaceForFSEncapsulation::CloseFS(CPluginFSInterfaceAbstract* fs)
{
    CPluginData* data = Plugins.GetPluginData(Interface);
    if (data == NULL || !data->GetLoaded())
    {
        TRACE_E("Incorrect call to CPluginInterfaceForFSEncapsulation::CloseFS()");
        return;
    }
#ifdef _DEBUG
    if (--data->OpenedFSCounter < 0)
    {
        TRACE_E("OpenedFSCounter is negative number - too much calls to CloseFS()");
    }
#endif // _DEBUG
    CALL_STACK_MESSAGE3("CPluginInterfaceForFSEncapsulation::CloseFS() (%s v. %s)",
                        data->DLLName, data->Version);
    EnterPlugin();
    Interface->CloseFS(fs);
    Plugins.KillPluginFSTimer(fs, TRUE, 0); // we must cancel timers for the closing FS (they could not be delivered and TRACE_E would appear)
    LeavePlugin();

    if (MainWindow != NULL)
    {
        MainWindow->ClearPluginFSFromHistory(fs);
        if (MainWindow->LeftPanel != NULL)
            MainWindow->LeftPanel->ClearPluginFSFromHistory(fs);
        if (MainWindow->RightPanel != NULL)
            MainWindow->RightPanel->ClearPluginFSFromHistory(fs);
    }
}

void CPluginInterfaceForFSEncapsulation::ExecuteChangeDriveMenuItem(int panel)
{
    EnterPlugin();
    Interface->ExecuteChangeDriveMenuItem(panel);
    LeavePlugin();
}

BOOL CPluginInterfaceForFSEncapsulation::ChangeDriveMenuItemContextMenu(HWND parent, int panel, int x, int y,
                                                                        CPluginFSInterfaceAbstract* pluginFS,
                                                                        const char* pluginFSName, int pluginFSNameIndex,
                                                                        BOOL isDetachedFS, BOOL& refreshMenu,
                                                                        BOOL& closeMenu, int& postCmd, void*& postCmdParam)
{
    EnterPlugin();
    BOOL r = Interface->ChangeDriveMenuItemContextMenu(parent, panel, x, y, pluginFS,
                                                       pluginFSName, pluginFSNameIndex,
                                                       isDetachedFS, refreshMenu,
                                                       closeMenu, postCmd, postCmdParam);
    LeavePlugin();
    return r;
}

void CPluginInterfaceForFSEncapsulation::ExecuteChangeDrivePostCommand(int panel, int postCmd, void* postCmdParam)
{
    CPluginData* data = Plugins.GetPluginData(Interface);
    if (data == NULL || !data->GetLoaded())
    {
        TRACE_E("Incorrect call to CPluginInterfaceForFSEncapsulation::ExecuteChangeDrivePostCommand()");
        return;
    }
    CALL_STACK_MESSAGE5("CPluginInterfaceForFSEncapsulation::ExecuteChangeDrivePostCommand(%d, %d, ) (%s v. %s)",
                        panel, postCmd, data->DLLName, data->Version);
    EnterPlugin();
    Interface->ExecuteChangeDrivePostCommand(panel, postCmd, postCmdParam);
    LeavePlugin();
}

void CPluginInterfaceForFSEncapsulation::ExecuteOnFS(int panel, CPluginFSInterfaceAbstract* pluginFS,
                                                     const char* pluginFSName, int pluginFSNameIndex,
                                                     CFileData& file, int isDir)
{
    CPluginData* data = Plugins.GetPluginData(Interface);
    if (data == NULL || !data->GetLoaded())
    {
        TRACE_E("Incorrect call to CPluginInterfaceForFSEncapsulation::ExecuteOnFS()");
        return;
    }
    CALL_STACK_MESSAGE7("CPluginInterfaceForFSEncapsulation::ExecuteOnFS(%d, , %s, %d, , %d) (%s v. %s)",
                        panel, pluginFSName, pluginFSNameIndex, isDir, data->DLLName, data->Version);
    EnterPlugin();
    Interface->ExecuteOnFS(panel, pluginFS, pluginFSName, pluginFSNameIndex, file, isDir);
    LeavePlugin();
}

BOOL CPluginInterfaceForFSEncapsulation::DisconnectFS(HWND parent, BOOL isInPanel, int panel,
                                                      CPluginFSInterfaceAbstract* pluginFS,
                                                      const char* pluginFSName, int pluginFSNameIndex)
{
    CPluginData* data = Plugins.GetPluginData(Interface);
    if (data == NULL || !data->GetLoaded())
    {
        TRACE_E("Incorrect call to CPluginInterfaceForFSEncapsulation::DisconnectFS()");
        return FALSE;
    }
    CALL_STACK_MESSAGE7("CPluginInterfaceForFSEncapsulation::DisconnectFS(, %d, %d, , %s, %d) (%s v. %s)",
                        isInPanel, panel, pluginFSName, pluginFSNameIndex, data->DLLName, data->Version);
    EnterPlugin();
    BOOL ret = Interface->DisconnectFS(parent, isInPanel, panel, pluginFS, pluginFSName, pluginFSNameIndex);
    LeavePlugin();
    return ret;
}

void CPluginInterfaceForFSEncapsulation::ConvertPathToInternal(const char* fsName, int fsNameIndex,
                                                               char* fsUserPart)
{
    CPluginData* data = Plugins.GetPluginData(Interface);
    if (data == NULL || !data->GetLoaded())
    {
        TRACE_E("Incorrect call to CPluginInterfaceForFSEncapsulation::ConvertPathToInternal()");
        return;
    }
    CALL_STACK_MESSAGE6("CPluginInterfaceForFSEncapsulation::ConvertPathToInternal(%s, %d, %s) (%s v. %s)",
                        fsName, fsNameIndex, fsUserPart, data->DLLName, data->Version);
    EnterPlugin();
    Interface->ConvertPathToInternal(fsName, fsNameIndex, fsUserPart);
    LeavePlugin();
}

void CPluginInterfaceForFSEncapsulation::ConvertPathToExternal(const char* fsName, int fsNameIndex,
                                                               char* fsUserPart)
{
    CPluginData* data = Plugins.GetPluginData(Interface);
    if (data == NULL || !data->GetLoaded())
    {
        TRACE_E("Incorrect call to CPluginInterfaceForFSEncapsulation::ConvertPathToExternal()");
        return;
    }
    CALL_STACK_MESSAGE6("CPluginInterfaceForFSEncapsulation::ConvertPathToExternal(%s, %d, %s) (%s v. %s)",
                        fsName, fsNameIndex, fsUserPart, data->DLLName, data->Version);
    EnterPlugin();
    Interface->ConvertPathToExternal(fsName, fsNameIndex, fsUserPart);
    LeavePlugin();
}

void CPluginInterfaceEncapsulation::ReleasePluginDataInterface(CPluginDataInterfaceAbstract* pluginData)
{
    CPluginData* data = Plugins.GetPluginData(Interface);
    if (data == NULL || !data->GetLoaded())
    {
        TRACE_E("Incorrect call to CPluginInterfaceEncapsulation::ReleasePluginDataInterface()");
        return;
    }
#ifdef _DEBUG
    if (--data->OpenedPDCounter < 0)
    {
        TRACE_E("OpenedPDCounter is negative number - too much calls to ReleasePluginDataInterface()");
    }
#endif // _DEBUG
    CALL_STACK_MESSAGE3("CPluginInterfaceEncapsulation::ReleasePluginDataInterface() (%s v. %s)",
                        data->DLLName, data->Version);
    EnterPlugin();
    Interface->ReleasePluginDataInterface(pluginData);
    LeavePlugin();
}

//
// ****************************************************************************
// CPluginDataInterfaceEncapsulation
//

void CPluginDataInterfaceEncapsulation::ReleaseFilesOrDirs(CFilesArray* filesOrDirs, BOOL areDirs)
{
    SLOW_CALL_STACK_MESSAGE4("CPluginDataInterfaceEncapsulation::ReleaseFilesOrDirs(, %d) (%s v. %s)",
                             areDirs, DLLName, Version);
    EnterPlugin();
    int i;
    for (i = 0; i < filesOrDirs->Count; i++)
    {
        Interface->ReleasePluginData(filesOrDirs->At(i), areDirs);
    }
    LeavePlugin();
}

//
// ****************************************************************************
// CSalamanderDebug
//

void CSalamanderDebug::TraceAttachThread(HANDLE thread, unsigned tid)
{
#if defined(MULTITHREADED_TRACE_ENABLE) && defined(TRACE_ENABLE)
    HANDLE handle;
    if (NOHANDLES(DuplicateHandle(GetCurrentProcess(), thread, GetCurrentProcess(), // HANDLES cannot be used here; the thread handle may come from another module
                                  &handle, 0, FALSE, DUPLICATE_SAME_ACCESS)))       // TRACE does not use HANDLES
    {
        HANDLES(EnterCriticalSection(&__Trace.CriticalSection));
        if (!__Trace.ThreadCache.Add(handle, tid))
            NOHANDLES(CloseHandle(handle));
        HANDLES(LeaveCriticalSection(&__Trace.CriticalSection));
    }
#endif // defined(MULTITHREADED_TRACE_ENABLE) && defined(TRACE_ENABLE)
}

void CSalamanderDebug::TraceSetThreadName(const char* name)
{
    SetTraceThreadName(name);
}

void CSalamanderDebug::TraceSetThreadNameW(const WCHAR* name)
{
    SetTraceThreadNameW(name);
}

void CSalamanderDebug::SetThreadNameInVC(const char* name)
{
    ::SetThreadNameInVC(name);
}

void CSalamanderDebug::SetThreadNameInVCAndTrace(const char* name)
{
    ::SetThreadNameInVCAndTrace(name);
}

void CSalamanderDebug::TraceConnectToServer()
{
    ConnectToTraceServer();
}

void CSalamanderDebug::AddModuleWithPossibleMemoryLeaks(const char* fileName)
{
#ifdef _DEBUG
    ::AddModuleWithPossibleMemoryLeaks(fileName);
#endif // _DEBUG
}

void CSalamanderDebug::TraceI(const char* file, int line, const char* str)
{
    TRACE_MI(file, line, str);
}

void CSalamanderDebug::TraceIW(const WCHAR* file, int line, const WCHAR* str)
{
    TRACE_MIW(file, line, str);
}

void CSalamanderDebug::TraceE(const char* file, int line, const char* str)
{
    TRACE_ME(file, line, str);
}

void CSalamanderDebug::TraceEW(const WCHAR* file, int line, const WCHAR* str)
{
    TRACE_MEW(file, line, str);
}

unsigned CallWithCallStackEHBody(const char* dllName, const char* version,
                                 unsigned(WINAPI* threadBody)(void*), void* param)
{
    CALL_STACK_MESSAGE3("Plugin Thread (%s v. %s)", dllName, version);
    return threadBody(param);
}

unsigned
CSalamanderDebug::CallWithCallStackEH(unsigned(WINAPI* threadBody)(void*), void* param)
{
#ifndef CALLSTK_DISABLE
    __try
    {
#endif // CALLSTK_DISABLE
        return CallWithCallStackEHBody(DLLName, Version, threadBody, param);
#ifndef CALLSTK_DISABLE
    }
    __except (CCallStack::HandleException(GetExceptionInformation()))
    {
        TRACE_I("Thread address " << threadBody << ": calling ExitProcess(1).");
        //    ExitProcess(1);
        TerminateProcess(GetCurrentProcess(), 1); // harder exit (this call still performs some operations)
        return 1;
    }
#endif // CALLSTK_DISABLE
}

unsigned
CSalamanderDebug::CallWithCallStack(unsigned(WINAPI* threadBody)(void*), void* param)
{
#ifndef CALLSTK_DISABLE
    CCallStack stack;
#endif // CALLSTK_DISABLE
    return CallWithCallStackEH(threadBody, param);
}

// so that we don't include the entire intrin.h
extern "C"
{
    void* _AddressOfReturnAddress(void);
}

void CSalamanderDebug::Push(const char* format, va_list args, CCallStackMsgContext* callStackMsgContext,
                            BOOL doNotMeasureTimes)
{
#ifndef CALLSTK_DISABLE
    CCallStack* stack = CCallStack::GetThis();
    if (stack != NULL)
    {
#if (defined(_DEBUG) || defined(CALLSTK_MEASURETIMES)) && !defined(CALLSTK_DISABLEMEASURETIMES)
        LARGE_INTEGER pushTime;
        QueryPerformanceCounter(&pushTime);
#endif                             // (defined(_DEBUG) || defined(CALLSTK_MEASURETIMES)) && !defined(CALLSTK_DISABLEMEASURETIMES)
        stack->Push(format, args); // unhandled threads have TLS set to NULL
#if (defined(_DEBUG) || defined(CALLSTK_MEASURETIMES)) && !defined(CALLSTK_DISABLEMEASURETIMES)
        if (callStackMsgContext != NULL)
        {
            QueryPerformanceCounter(&callStackMsgContext->StartTime);
            callStackMsgContext->PushesCounterStart = stack->PushesCounter;
            if (!doNotMeasureTimes)
                stack->PushPerfTimeCounter.QuadPart += callStackMsgContext->StartTime.QuadPart - pushTime.QuadPart;
            else
                stack->IgnoredPushPerfTimeCounter.QuadPart += callStackMsgContext->StartTime.QuadPart - pushTime.QuadPart;
            callStackMsgContext->PushPerfTimeCounterStart.QuadPart = stack->PushPerfTimeCounter.QuadPart;
            callStackMsgContext->IgnoredPushPerfTimeCounterStart.QuadPart = stack->IgnoredPushPerfTimeCounter.QuadPart;

            __try
            {
                callStackMsgContext->PushCallerAddress = *(DWORD_PTR*)_AddressOfReturnAddress();
                if (!doNotMeasureTimes)
                {
                    stack->CheckCallFrequency(callStackMsgContext->PushCallerAddress,
                                              &pushTime, &callStackMsgContext->StartTime);
                }
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                callStackMsgContext->PushCallerAddress = 0;
            }
        }
        else
        {
            TRACE_I("CSalamanderDebug::Push(): callStackMsgContext == NULL! (not DEBUG version or missing macro CALLSTK_MEASURETIMES)");
        }
#endif // (defined(_DEBUG) || defined(CALLSTK_MEASURETIMES)) && !defined(CALLSTK_DISABLEMEASURETIMES)
        stack->PushPluginDLLName(DLLName);
    }
    else
    {
        TRACE_E("Invalid use of CALL_STACK_MESSAGE: call-stack object was not defined in this thread. Format=\"" << format << "\"");
#if (defined(_DEBUG) || defined(CALLSTK_MEASURETIMES)) && !defined(CALLSTK_DISABLEMEASURETIMES)
        if (callStackMsgContext != NULL)
        {
            callStackMsgContext->PushesCounterStart = 0;
            callStackMsgContext->StartTime.QuadPart = 0;
            callStackMsgContext->PushCallerAddress = 0;
            callStackMsgContext->PushPerfTimeCounterStart.QuadPart = 0;
            callStackMsgContext->IgnoredPushPerfTimeCounterStart.QuadPart = 0;
        }
#endif // (defined(_DEBUG) || defined(CALLSTK_MEASURETIMES)) && !defined(CALLSTK_DISABLEMEASURETIMES)
    }
    va_end(args);
#endif // CALLSTK_DISABLE
}

void CSalamanderDebug::Pop(CCallStackMsgContext* callStackMsgContext)
{
#ifndef CALLSTK_DISABLE
    CCallStack* stack = CCallStack::GetThis();
    if (stack != NULL)
    {
#if (defined(_DEBUG) || defined(CALLSTK_MEASURETIMES)) && !defined(CALLSTK_DISABLEMEASURETIMES)
        BOOL printCallStackTop = FALSE;
        if (callStackMsgContext != NULL)
        {
            __int64 internalPushPerfTime = stack->PushPerfTimeCounter.QuadPart - callStackMsgContext->PushPerfTimeCounterStart.QuadPart;
            if (internalPushPerfTime > 0) // only if there were nested Push calls
            {
                LARGE_INTEGER endTime;
                QueryPerformanceCounter(&endTime);
                __int64 realPerfTime = (endTime.QuadPart - callStackMsgContext->StartTime.QuadPart) -
                                       (stack->IgnoredPushPerfTimeCounter.QuadPart - callStackMsgContext->IgnoredPushPerfTimeCounterStart.QuadPart); // subtract times of ignored (unmeasured) Pushes to avoid artificially improving the ratio
                if (realPerfTime / internalPushPerfTime < CALLSTK_MINRATIO && realPerfTime > 0 &&
                    ((realPerfTime * 1000) / CCallStack::SavedPerfFreq.QuadPart) > CALLSTK_MINWARNTIME)
                {
                    DWORD aproxMinCallsCount = (DWORD)(((CCallStack::SpeedBenchmark * (internalPushPerfTime + stack->IgnoredPushPerfTimeCounter.QuadPart - callStackMsgContext->IgnoredPushPerfTimeCounterStart.QuadPart) * 1000) /
                                                        (CALLSTK_BENCHMARKTIME * CCallStack::SavedPerfFreq.QuadPart)) /
                                                       3); // assume 3x slower than the measured call-stack macro
                    if (CCallStack::SpeedBenchmark != 0 && aproxMinCallsCount < stack->PushesCounter - callStackMsgContext->PushesCounterStart)
                    { // suppress cases of increased time when rescheduling a process/thread (can measure 50ms for 280 call-stack calls)
                        TRACE_E("Call Stack Messages Slowdown Detected: time ratio callstack/total: " << (DWORD)(100 * internalPushPerfTime / realPerfTime) << "%, total time: " << (DWORD)((realPerfTime * 1000) / CCallStack::SavedPerfFreq.QuadPart) << "ms, push time: " << (DWORD)(internalPushPerfTime * 1000 / CCallStack::SavedPerfFreq.QuadPart) << "ms, ignored pushes: " << (DWORD)((stack->IgnoredPushPerfTimeCounter.QuadPart - callStackMsgContext->IgnoredPushPerfTimeCounterStart.QuadPart) * 1000 / CCallStack::SavedPerfFreq.QuadPart) << "ms, call address: 0x" << std::hex << callStackMsgContext->PushCallerAddress << std::dec << " (see next line in trace-server for text), count: " << (stack->PushesCounter - callStackMsgContext->PushesCounterStart));
                        printCallStackTop = TRUE;
                    }
                }
            }
        }
        else
        {
            TRACE_I("CSalamanderDebug::Pop(): callStackMsgContext == NULL! (not DEBUG version or missing macro CALLSTK_MEASURETIMES)");
        }
        stack->Pop(printCallStackTop); // unhandled threads have TLS set to NULL
#else                                  // (defined(_DEBUG) || defined(CALLSTK_MEASURETIMES)) && !defined(CALLSTK_DISABLEMEASURETIMES)
        stack->Pop(); // unhandled threads have TLS set to NULL
#endif                                 // (defined(_DEBUG) || defined(CALLSTK_MEASURETIMES)) && !defined(CALLSTK_DISABLEMEASURETIMES)
        stack->PopPluginDLLName();
    }
    else
    {
        TRACE_E("Invalid use of CALL_STACK_MESSAGE: call-stack object was not defined in this thread.");
    }
#endif // CALLSTK_DISABLE
}

//
// ****************************************************************************
// CSalamanderConnect
//

void CSalamanderConnect::AddCustomPacker(const char* title, const char* defaultExtension, BOOL update)
{
    CALL_STACK_MESSAGE4("CSalamanderConnect::AddCustomPacker(%s, %s, %d)", title, defaultExtension, update);
    if (CustomPack)
    {
        int i = PackerConfig.AddPacker(TRUE);
        if (i != -1)
            PackerConfig.SetPacker(i, -Index - 1, title, defaultExtension, FALSE);
    }
    else
    {
        if (update)
        {
            int i;
            for (i = 0; i < PackerConfig.GetPackersCount(); i++)
            {
                if (PackerConfig.GetPackerType(i) == -Index - 1) // found, restore the data
                {
                    PackerConfig.SetPacker(i, -Index - 1, title, defaultExtension, FALSE);
                    return;
                }
            }
        }
    }
}

void CSalamanderConnect::AddCustomUnpacker(const char* title, const char* masks, BOOL update)
{
    CALL_STACK_MESSAGE4("CSalamanderConnect::AddCustomUnpacker(%s, %s, %d)", title, masks, update);
    if (CustomUnpack)
    {
        int i = UnpackerConfig.AddUnpacker(TRUE);
        if (i != -1)
            UnpackerConfig.SetUnpacker(i, -Index - 1, title, masks, FALSE);
    }
    else
    {
        if (update)
        {
            int i;
            for (i = 0; i < UnpackerConfig.GetUnpackersCount(); i++)
            {
                if (UnpackerConfig.GetUnpackerType(i) == -Index - 1) // found, restore the data
                {
                    UnpackerConfig.SetUnpacker(i, -Index - 1, title, masks, FALSE);
                    return;
                }
            }
        }
    }
}

void CSalamanderConnect::AddViewer(const char* masks, BOOL force)
{
    CALL_STACK_MESSAGE3("CSalamanderConnect::AddViewer(%s, %d)", masks, force);
    if (strchr(masks, '|') != NULL)
    {
        TRACE_E("CSalamanderConnect::AddViewer(): you can not use character '|', sorry"); // '|' acts as negation in group masks; merging masks in GetViewersAssoc can't handle it
        return;
    }
    if (Viewer || force)
    {
        char ext[300];        // copy of masks (replace ';' with '\0')
        char ext2[300];       // used to split found masks (replace ';' with '\0'); also stores the "force" result
        if (!Viewer && force) // this is an update, not an installation, so check whether it is already on the list
        {
            int len = (int)strlen(masks);
            if (len > 299)
                len = 299;
            memcpy(ext, masks, len);
            ext[len] = 0;
            TDirectArray<char*> extArray(10, 5); // array of extensions from masks
            char* s = ext + len;
            while (s > ext)
            {
                while (--s >= ext)
                {
                    if (*s == ';')
                    {
                        char* p = s;
                        while (--p >= ext && *p == ';')
                            ;
                        if (((s - p) & 1) == 1)
                            break;
                        s = p + 1;
                    }
                }
                if (s >= ext)
                    *s = 0;
                char* ss = s + 1 + strlen(s + 1);
                while (--ss >= s + 1 && *ss <= ' ')
                    ;
                *(ss + 1) = 0; // trim the spaces at the end of the mask
                ss = s + 1;
                while (*ss != 0 && *ss <= ' ')
                    ss++;     // skip spaces at the beginning of the mask
                if (*ss != 0) // if the mask is not empty, add it to the array
                {
                    extArray.Insert(0, ss); // one of the extensions series, O(n^2) to preserve the order
                    if (!extArray.IsGood())
                        extArray.ResetState();
                }
            }

            // trim the list of extensions (masks) by removing those already registered...
            int i;
            for (i = 0; i < MainWindow->ViewerMasks->Count; i++)
            {
                if (MainWindow->ViewerMasks->At(i)->ViewerType == -Index - 1) // correct plugin
                {
                    const char* m = MainWindow->ViewerMasks->At(i)->Masks->GetMasksString();
                    len = (int)strlen(m);
                    if (len > 299)
                        len = 299;
                    memcpy(ext2, m, len);
                    ext2[len] = 0;
                    s = ext2 + len;
                    while (s > ext2)
                    {
                        while (--s >= ext2)
                        {
                            if (*s == ';')
                            {
                                char* p = s;
                                while (--p >= ext2 && *p == ';')
                                    ;
                                if (((s - p) & 1) == 1)
                                    break;
                                s = p + 1;
                            }
                        }
                        if (s >= ext2)
                            *s = 0;
                        char* ss = s + 1 + strlen(s + 1);
                        while (--ss >= s + 1 && *ss <= ' ')
                            ;
                        *(ss + 1) = 0; // trim spaces at the end of the mask
                        ss = s + 1;
                        while (*ss != 0 && *ss <= ' ')
                            ss++; // skip spaces at the beginning of the mask
                        int k;
                        for (k = 0; k < extArray.Count; k++)
                        {
                            if (StrICmp(ss, extArray[k]) == 0) // this mask is already present; do not add it
                            {
                                extArray.Delete(k);
                                if (!extArray.IsGood())
                                    extArray.ResetState();
                                k--;
                            }
                        }
                    }
                }
            }
            if (extArray.Count == 0)
                return; // empty mask -> nothing to do
            // rejoin the mask 'masks' (the useful remainder)
            s = ext2;
            int k;
            for (k = 0; k < extArray.Count; k++)
            {
                if (extArray[k][0] == ';' && s != ext2)
                    *s++ = ' '; // the space is necessary (otherwise the previous ';' would not act as a separator and would merge with this ';')
                strcpy(s, extArray[k]);
                if (k + 1 < extArray.Count)
                    strcat(s, ";");
                s += strlen(s);
            }
            masks = ext2;
        }

        if (Viewer && !force || // plugin installation
            !Viewer && force)   // plugin update, but not during its installation
        {
            CViewerMasksItem* item = new CViewerMasksItem(masks, "", "", "", -Index - 1, FALSE);
            if (item != NULL && item->IsGood())
            {
                MainWindow->EnterViewerMasksCS();
                MainWindow->ViewerMasks->Insert(0, item);
                if (MainWindow->ViewerMasks->IsGood())
                    item = NULL;
                else
                    MainWindow->ViewerMasks->ResetState();
                MainWindow->LeaveViewerMasksCS();
            }
            if (item != NULL)
                delete item;
        }
    }
}

int StrICmpIgnoreSpacesOnStartAndEnd(const char* s1, const char* s2)
{
    while (*s1 != 0 && *s1 <= ' ')
        s1++;
    while (*s2 != 0 && *s2 <= ' ')
        s2++;
    while (*s1 != 0 && LowerCase[*s1] == LowerCase[*s2])
    {
        s1++;
        s2++;
    }
    while (*s1 != 0 && *s1 <= ' ')
        s1++;
    while (*s2 != 0 && *s2 <= ' ')
        s2++;
    if (*s1 == 0 && *s2 == 0)
        return 0;
    if ((unsigned)LowerCase[*s1] < (unsigned)LowerCase[*s2])
        return -1;
    else
        return 1;
}

void CSalamanderConnect::ForceRemoveViewer(const char* mask)
{
    CALL_STACK_MESSAGE2("CSalamanderConnect::ForceRemoveViewer(%s)", mask);
    char ext2[300]; // used to split found masks (replace ';' with '\0')
    int i;
    for (i = 0; i < MainWindow->ViewerMasks->Count; i++)
    {
        if (MainWindow->ViewerMasks->At(i)->ViewerType == -Index - 1) // correct plugin
        {
            const char* m = MainWindow->ViewerMasks->At(i)->Masks->GetMasksString();
            int len = (int)strlen(m);
            if (len > 299)
                len = 299;
            memcpy(ext2, m, len);
            ext2[len] = 0;
            char* s = ext2 + len;
            // find and eliminate the extension 'mask', side effect of removing the ';' (replacing it with 0)
            while (s > ext2)
            {
                while (--s >= ext2)
                {
                    if (*s == ';')
                    {
                        char* p = s;
                        while (--p >= ext2 && *p == ';')
                            ;
                        if (((s - p) & 1) == 1)
                            break;
                        s = p + 1;
                    }
                }
                if (s >= ext2)
                    *s = 0;
                if (StrICmpIgnoreSpacesOnStartAndEnd(s + 1, mask) == 0) // we are looking for this mask, we will delete it
                {
                    int sLen = (int)strlen(s + 1);
                    memmove(s + 1, s + 1 + sLen + 1, len - ((s + 1) - ext2) - sLen);
                    if (len > sLen + 1)
                        len -= sLen + 1;
                    else
                        ext2[(len = 0)] = 0;
                }
            }
            // restore ';'
            s = ext2;
            while (s - ext2 < len)
            {
                if (*s == 0)
                    *s = ';';
                s++;
            }
            if (ext2[0] != 0) // mask changed
            {
                if (strcmp(ext2, m) != 0)
                    MainWindow->ViewerMasks->At(i)->Set(ext2, "", "", "");
            }
            else // remove the entry (the last mask was removed)
            {
                MainWindow->EnterViewerMasksCS();
                MainWindow->ViewerMasks->Delete(i);
                if (!MainWindow->ViewerMasks->IsGood())
                    MainWindow->ViewerMasks->ResetState();
                MainWindow->LeaveViewerMasksCS();
                i--;
            }
        }
    }
}

void CSalamanderConnect::AddPanelArchiver(const char* extensions, BOOL edit, BOOL updateExts)
{
    CALL_STACK_MESSAGE3("CSalamanderConnect::AddPanelArchiver(%s, %d)", extensions, edit);

    if (!PanelView && (!edit || !PanelEdit) && !updateExts)
        return; // nothing to do (neither a plugin upgrade nor extension update)

    char ext[300]; // copy of extensions (replace ';' with '\0')
    int len = (int)strlen(extensions);
    if (len > 299)
        len = 299;
    memcpy(ext, extensions, len);
    ext[len] = 0;
    TDirectArray<char*> extArray(10, 5); // array of extensions from "extensions"
    char* s = ext + len;
    while (s > ext)
    {
        while (--s >= ext && *s != ';')
            ;
        if (s >= ext)
            *s = 0;
        extArray.Insert(0, s + 1); // one of the extensions series, O(n^2) to preserve the order
        if (!extArray.IsGood())
            extArray.ResetState();
    }

    int index = -1; // index of the sought intersection of extensions, or of a record where the plugin provides at least
                    // "view" when updating extensions (the plugin extends/modifies an existing record)
    char ext2[300]; // copy of the extension from PackerFormatConfig (replace ';' with '\0')
    int i;
    for (i = 0; i < PackerFormatConfig.GetFormatsCount(); i++)
    {
        BOOL found = FALSE; // TRUE if this plugin provides at least "view" during extension update
        if (updateExts)     // when updating extensions
        {
            if (PackerFormatConfig.GetUnpackerIndex(i) == -Index - 1) // and if the plugin is configured at least for "view"
            {
                found = TRUE;
            }
            else
                continue; // this is an extension upgrade; we don't look for intersections
        }

        len = (int)strlen(PackerFormatConfig.GetExt(i));
        if (len > 299)
            len = 299;
        memcpy(ext2, PackerFormatConfig.GetExt(i), len);
        ext2[len] = 0;
        s = ext2 + len;
        while (s > ext2)
        {
            while (--s >= ext2 && *s != ';')
                ;
            if (s >= ext2)
                *s = 0;
            int j;
            for (j = 0; j < extArray.Count; j++)
            {
                if (found || StrICmp(s + 1, extArray[j]) == 0) // extension update or the extension sets have a non-empty intersection
                {
                    index = i;

                    if (!found || StrICmp(s + 1, extArray[j]) == 0) // only if the extensions match
                    {
                        extArray.Delete(j); // it's already in ext2, so it doesn't need to be in ext
                        if (!extArray.IsGood())
                            extArray.ResetState();
                    }
                    // scan the rest of ext2 and remove matching extensions from ext
                    BOOL firstRound = TRUE;
                    while (s > ext2)
                    {
                        if (!firstRound || !found)
                        {
                            while (--s >= ext2 && *s != ';')
                                ;
                            if (s >= ext2)
                                *s = 0;
                        }
                        for (j = 0; j < extArray.Count; j++)
                        {
                            if (StrICmp(s + 1, extArray[j]) == 0) // another identical extension
                            {
                                extArray.Delete(j); // it's already in ext2, so it doesn't need to be in ext
                                if (!extArray.IsGood())
                                    extArray.ResetState();
                                break;
                            }
                        }
                        firstRound = FALSE;
                    }
                    break;
                }
            }
        }
        if (index != -1)
            break; // index found
    }

    BOOL newItem = FALSE;
    if (index == -1) // extensions contain brand new types of extensions; we may add a new entry later
    {
        newItem = TRUE;
        ext2[0] = 0;
    }
    else
        strcpy(ext2, PackerFormatConfig.GetExt(index));

    // in ext2, we prepare the union of the old extensions and the new extensions, or only the new extensions (if applicable)
    len = (int)strlen(ext2);
    if (len > 0 && ext2[len - 1] == ';')
        len--;
    for (i = 0; i < extArray.Count; i++)
    {
        int len2 = (int)strlen(extArray[i]);
        if (len + len2 + 1 <= 300) // add the extension to ext2 if it fits
        {
            if (len != 0)
                ext2[len] = ';';
            else
                len--;
            strcpy(ext2 + len + 1, extArray[i]);
            len += len2 + 1;
        }
    }

    BOOL usePacker;
    int packerIndex;
    int unpackerIndex;
    if (!newItem)
    {
        if (!PackerFormatConfig.GetUsePacker(index))
            usePacker = FALSE;
        else
        {
            usePacker = TRUE;
            packerIndex = PackerFormatConfig.GetPackerIndex(index);
        }
        unpackerIndex = PackerFormatConfig.GetUnpackerIndex(index);
    }
    else
        usePacker = FALSE;

    BOOL change = FALSE; // any changes in the view and/or edit settings?
    if (PanelView && edit && PanelEdit)
    {
        packerIndex = unpackerIndex = -Index - 1; // view & edit
        usePacker = TRUE;
        change = TRUE;
    }
    else
    {
        if (PanelView) // view
        {
            /*    // commented out because otherwise, in the plugin's ::Connect call to AddPanelArchiver,
      // it is enough to set the parameter 'edit'==TRUE and even a plugin that does not provide panel edit
      // would be marked here as "panel edit" for the given extensions, which is of course wrong
      if (newItem && edit)
      {
        packerIndex = -Index - 1;
        usePacker = TRUE;
      }
*/
            unpackerIndex = -Index - 1;
            change = TRUE;
        }
        else
        {
            if (edit && PanelEdit) // edit
            {
                usePacker = TRUE;
                packerIndex = -Index - 1;
                change = TRUE;
            }
            //      if (newItem)     // the user probably does not want it, so we will not add it automatically
            //      {
            //        unpackerIndex = -Index - 1;
            //        change = TRUE;
            //      }
        }
    }
    if (updateExts && newItem) // the user removed all plugin entries; add at least the new ones
    {
        CPluginData* p = Plugins.Get(Index);
        if (p != NULL && p->SupportPanelView)
        {
            packerIndex = unpackerIndex = -Index - 1; // view and possibly an edit
            usePacker = p->SupportPanelEdit;
            change = TRUE;
        }
    }
    if (updateExts && !newItem &&          // update the extension list (only if the record exists)
            -Index - 1 == unpackerIndex || // and this plugin provides at least "view" (otherwise updating extensions makes no sense)
        change)                            // only when there is a change (otherwise unwanted auto-adding
    {                                      // of supported extensions would occur)
        if (newItem)                       // a new record must be added
        {
            index = PackerFormatConfig.AddFormat();
            if (index == -1)
                return; // error
        }
        PackerFormatConfig.SetFormat(index, ext2, usePacker, usePacker ? packerIndex : -1, unpackerIndex, FALSE);
        PackerFormatConfig.BuildArray();
    }
}

void CSalamanderConnect::ForceRemovePanelArchiver(const char* extension)
{
    CALL_STACK_MESSAGE2("CSalamanderConnect::ForceRemovePanelArchiver(%s)", extension);
    BOOL needBuild = FALSE;

NEXT_ROUND:

    for (int i = 0; i < PackerFormatConfig.GetFormatsCount(); i++)
    {
        if (PackerFormatConfig.GetUnpackerIndex(i) == -Index - 1) // if the plugin is configured at least for "view"
        {
            char ext[300];
            lstrcpyn(ext, PackerFormatConfig.GetExt(i), _countof(ext));
            char* s = ext + strlen(ext);
            char* extEnd = NULL;
            while (s > ext)
            {
                while (--s >= ext && *s != ';')
                    ;
                if (extEnd != NULL)
                    *extEnd = 0;
                if (StrICmp(s + 1, extension) == 0) // requested extension found
                {
                    if (s < ext)
                    {
                        if (extEnd != NULL)
                            memmove(ext, extEnd + 1, strlen(extEnd + 1) + 1);
                        else
                            ext[0] = 0;
                    }
                    else
                    {
                        if (extEnd != NULL)
                            memmove(s + 1, extEnd + 1, strlen(extEnd + 1) + 1);
                        else
                            *s = 0;
                    }
                    if (ext[0] != 0)
                    {
                        PackerFormatConfig.SetFormat(i, ext,
                                                     PackerFormatConfig.GetUsePacker(i),
                                                     PackerFormatConfig.GetPackerIndex(i),
                                                     PackerFormatConfig.GetUnpackerIndex(i),
                                                     PackerFormatConfig.GetOldType(i));
                    }
                    else
                        PackerFormatConfig.DeleteFormat(i);
                    needBuild = TRUE;
                    goto NEXT_ROUND; // restart the entire search (minor issue = no point in optimizations)
                }
                if (extEnd != NULL)
                    *extEnd = ';';
                extEnd = s;
            }
        }
    }
    if (needBuild)
        PackerFormatConfig.BuildArray();
}

void CSalamanderConnect::AddMenuItem(int iconIndex, const char* name, DWORD hotKey, int id, BOOL callGetState,
                                     DWORD state_or, DWORD state_and, DWORD skillLevel)
{
    CALL_STACK_MESSAGE9("CSalamanderConnect::AddMenuItem(%d, %s, %u, %d, 0x%X, 0x%X, 0x%X, 0x%X)",
                        iconIndex, name, hotKey, id, callGetState, state_or, state_and, skillLevel);
    if (iconIndex < -1)
        iconIndex = -1;
    CPluginData* p = Plugins.Get(Index);
    if (p != NULL)
    {
        if (!p->SupportDynMenuExt)
        {
            if (p->GetPluginInterfaceForMenuExt()->NotEmpty())
            {
                p->AddMenuItem(iconIndex, name, hotKey, id, callGetState, state_or, state_and,
                               skillLevel, pmitItemOrSeparator);
            }
            else
            {
                TRACE_E("Unable to add new menu item. The plug-in didn't provide interface for "
                        "menu extensions (see GetInterfaceForMenuExt).");
            }
        }
        else
            TRACE_E("CSalamanderConnect::AddMenuItem(): call ignored because you have dynamic menu (see FUNCTION_DYNAMICMENUEXT).");
    }
}

void CSalamanderConnect::AddSubmenuStart(int iconIndex, const char* name, int id, BOOL callGetState,
                                         DWORD state_or, DWORD state_and, DWORD skillLevel)
{
    CALL_STACK_MESSAGE8("CSalamanderConnect::AddSubmenuStart(%d, %s, %d, %d, 0x%X, 0x%X, 0x%X)",
                        iconIndex, name, id, callGetState, state_or, state_and, skillLevel);
    if (name == NULL)
    {
        TRACE_E("CSalamanderConnect::AddSubmenuStart(): 'name' may not be NULL!");
        return;
    }
    SubmenuLevel++;
    if (iconIndex < -1)
        iconIndex = -1;
    CPluginData* p = Plugins.Get(Index);
    if (p != NULL)
    {
        if (!p->SupportDynMenuExt)
        {
            if (p->GetPluginInterfaceForMenuExt()->NotEmpty())
            {
                p->AddMenuItem(iconIndex, name, 0, id, callGetState, state_or, state_and,
                               skillLevel, pmitStartSubmenu);
            }
            else
            {
                TRACE_E("Unable to add new menu item. The plugin didn't provide interface for "
                        "menu extensions (see GetInterfaceForMenuExt).");
            }
        }
        else
            TRACE_E("CSalamanderConnect::AddSubmenuStart(): call ignored because you have dynamic menu (see FUNCTION_DYNAMICMENUEXT).");
    }
}

void CSalamanderConnect::AddSubmenuEnd()
{
    CALL_STACK_MESSAGE1("CSalamanderConnect::AddSubmenuEnd()");
    if (SubmenuLevel > 0)
    {
        SubmenuLevel--;
        CPluginData* p = Plugins.Get(Index);
        if (p != NULL)
        {
            if (!p->SupportDynMenuExt)
            {
                if (p->GetPluginInterfaceForMenuExt()->NotEmpty())
                {
                    p->AddMenuItem(-1, NULL, 0, 0, FALSE, 0, 0, MENU_SKILLLEVEL_ALL, pmitEndSubmenu);
                }
                else
                {
                    TRACE_E("Unable to add new menu item. The plugin didn't provide interface for "
                            "menu extensions (see GetInterfaceForMenuExt).");
                }
            }
            else
                TRACE_E("CSalamanderConnect::AddSubmenuEnd(): call ignored because you have dynamic menu (see FUNCTION_DYNAMICMENUEXT).");
        }
    }
    else
        TRACE_E("Incorrect call to CSalamanderConnect::AddSubmenuEnd(): no submenu is opened!");
}

void CSalamanderConnect::SetChangeDriveMenuItem(const char* title, int iconIndex)
{
    CALL_STACK_MESSAGE3("CSalamanderConnect::SetChangeDriveMenuItem(%s, %d)", title, iconIndex);
    CPluginData* p = Plugins.Get(Index);
    if (p != NULL)
    {
        if (p->SupportFS)
        {
            if (p->ChDrvMenuFSItemName != NULL)
                free(p->ChDrvMenuFSItemName);
            p->ChDrvMenuFSItemName = NULL;
            p->ChDrvMenuFSItemIconIndex = -1;

            if (title == NULL)
            {
                TRACE_E("CSalamanderConnect::SetChangeDriveMenuItem(): 'title' may not be NULL!");
                return;
            }

            p->ChDrvMenuFSItemName = DupStr(title);
            if (p->ChDrvMenuFSItemName != NULL)
                p->ChDrvMenuFSItemIconIndex = iconIndex;
        }
        else
        {
            TRACE_E("Unable to set Change Drive menu item. The plugin didn't provide interface for "
                    "file-system (see GetInterfaceForFS).");
        }
    }
}

void CSalamanderConnect::SetThumbnailLoader(const char* masks)
{
    if (masks == NULL || *masks == 0)
    {
        TRACE_E("CSalamanderConnect::SetThumbnailLoader(): unexpected parameter value (NULL or empty string).");
        return;
    }

    CPluginData* p = Plugins.Get(Index);
    if (p != NULL)
    {
        if (p->GetPluginInterfaceForThumbLoader()->NotEmpty())
        {
            p->ThumbnailMasks.SetMasksString(masks);
            int err;
            if (!p->ThumbnailMasks.PrepareMasks(err)) // error
            {
                TRACE_E("Unable to set thumbnail loader masks. Error in group mask (syntactical).");
                p->ThumbnailMasks.SetMasksString("");
            }
        }
        else
        {
            TRACE_E("Unable to set thumbnail loader masks. The plugin didn't provide interface for "
                    "thumbnail loader (see GetPluginInterfaceForThumbLoader).");
        }
    }
}

void CSalamanderConnect::SetBitmapWithIcons(HBITMAP bitmap)
{
    if (bitmap == NULL)
    {
        TRACE_E("CSalamanderConnect::SetBitmapWithIcons(): 'bitmap' may not be NULL!");
        return;
    }

    CPluginData* p = Plugins.Get(Index);
    if (p != NULL)
    {
        //  copy the 'bitmap' into our DIB,
        // to which we will have access at the RAW-data level
        BITMAP bmp;
        GetObject(bitmap, sizeof(bmp), &bmp);

        if (p->PluginIcons != NULL)
        {
            delete p->PluginIcons;
            p->PluginIcons = NULL;
        }
        if (p->PluginIconsGray != NULL)
        {
            delete p->PluginIconsGray;
            p->PluginIconsGray = NULL;
        }

        p->PluginIcons = new CIconList();
        if (p->PluginIcons != NULL)
        {
            if (p->PluginIcons->CreateFromBitmap(bitmap, bmp.bmWidth / 16, RGB(255, 0, 255)))
            {
                p->PluginIconsGray = new CIconList();
                if (p->PluginIconsGray != NULL && !p->PluginIconsGray->CreateAsCopy(p->PluginIcons, TRUE))
                {
                    delete p->PluginIconsGray;
                    p->PluginIconsGray = NULL;
                }
            }
            else
            {
                delete p->PluginIcons;
                p->PluginIcons = NULL;
            }
        }
    }
}

void CSalamanderConnect::SetPluginIcon(int iconIndex)
{
    if (iconIndex < 0)
    {
        TRACE_E("CSalamanderConnect::SetPluginIcon(): 'iconIndex' may not be negative number!");
        return;
    }

    CPluginData* p = Plugins.Get(Index);
    if (p != NULL)
        p->PluginIconIndex = iconIndex;
}

void CSalamanderConnect::SetPluginMenuAndToolbarIcon(int iconIndex)
{
    CPluginData* p = Plugins.Get(Index);
    if (p != NULL)
    {
        p->PluginSubmenuIconIndex = iconIndex;
    }
}

void CSalamanderConnect::SetIconListForGUI(CGUIIconListAbstract* iconList)
{
    CPluginData* p = Plugins.Get(Index);
    if (p != NULL)
    {
        if (p->PluginIcons != NULL)
        {
            delete p->PluginIcons;
            p->PluginIcons = NULL;
        }
        if (p->PluginIconsGray != NULL)
        {
            delete p->PluginIconsGray;
            p->PluginIconsGray = NULL;
        }
        p->PluginIcons = (CIconList*)iconList;
        if (p->PluginIcons != NULL)
        {
            p->PluginIconsGray = new CIconList();
            if (p->PluginIconsGray != NULL && !p->PluginIconsGray->CreateAsCopy(p->PluginIcons, TRUE))
            {
                delete p->PluginIconsGray;
                p->PluginIconsGray = NULL;
            }
        }
    }
}

//
// ****************************************************************************
// CSalamanderBuildMenu
//

void CSalamanderBuildMenu::AddMenuItem(int iconIndex, const char* name, DWORD hotKey, int id, BOOL callGetState,
                                       DWORD state_or, DWORD state_and, DWORD skillLevel)
{
    CALL_STACK_MESSAGE9("CSalamanderBuildMenu::AddMenuItem(%d, %s, %u, %d, 0x%X, 0x%X, 0x%X, 0x%X)",
                        iconIndex, name, hotKey, id, callGetState, state_or, state_and, skillLevel);
    if (iconIndex < -1)
        iconIndex = -1;
    CPluginData* p = Plugins.Get(Index);
    if (p != NULL)
    {
        if (p->GetPluginInterfaceForMenuExt()->NotEmpty())
        {
            p->AddMenuItem(iconIndex, name, hotKey, id, callGetState, state_or, state_and,
                           skillLevel, pmitItemOrSeparator);
        }
        else
        {
            TRACE_E("Unable to add new menu item. The plug-in didn't provide interface for "
                    "menu extensions (see GetInterfaceForMenuExt).");
        }
    }
}

void CSalamanderBuildMenu::AddSubmenuStart(int iconIndex, const char* name, int id, BOOL callGetState,
                                           DWORD state_or, DWORD state_and, DWORD skillLevel)
{
    CALL_STACK_MESSAGE8("CSalamanderBuildMenu::AddSubmenuStart(%d, %s, %d, %d, 0x%X, 0x%X, 0x%X)",
                        iconIndex, name, id, callGetState, state_or, state_and, skillLevel);
    SubmenuLevel++;
    CPluginData* p = Plugins.Get(Index);
    if (name == NULL)
    {
        TRACE_E("CSalamanderBuildMenu::AddSubmenuStart(): 'name' may not be NULL!");
        return;
    }
    if (iconIndex < -1)
        iconIndex = -1;
    if (p != NULL)
    {
        if (p->GetPluginInterfaceForMenuExt()->NotEmpty())
        {
            p->AddMenuItem(iconIndex, name, 0, id, callGetState, state_or, state_and,
                           skillLevel, pmitStartSubmenu);
        }
        else
        {
            TRACE_E("Unable to add new menu item. The plugin didn't provide interface for "
                    "menu extensions (see GetInterfaceForMenuExt).");
        }
    }
}

void CSalamanderBuildMenu::AddSubmenuEnd()
{
    CALL_STACK_MESSAGE1("CSalamanderBuildMenu::AddSubmenuEnd()");
    if (SubmenuLevel > 0)
    {
        SubmenuLevel--;
        CPluginData* p = Plugins.Get(Index);
        if (p != NULL)
        {
            if (p->GetPluginInterfaceForMenuExt()->NotEmpty())
            {
                p->AddMenuItem(-1, NULL, 0, 0, FALSE, 0, 0, MENU_SKILLLEVEL_ALL, pmitEndSubmenu);
            }
            else
            {
                TRACE_E("Unable to add new menu item. The plugin didn't provide interface for "
                        "menu extensions (see GetInterfaceForMenuExt).");
            }
        }
    }
    else
        TRACE_E("Incorrect call to CSalamanderBuildMenu::AddSubmenuEnd(): no submenu is opened!");
}

void CSalamanderBuildMenu::SetIconListForMenu(CGUIIconListAbstract* iconList)
{
    CPluginData* p = Plugins.Get(Index);
    if (p != NULL)
    {
        p->ReleasePluginDynMenuIcons();
        p->PluginDynMenuIcons = (CIconList*)iconList;
    }
}

//
// ****************************************************************************
// CSalamanderRegistry
//

BOOL CSalamanderRegistry::ClearKey(HKEY key)
{
    CALL_STACK_MESSAGE1("CSalamanderRegistry::ClearKey()");
    return ::ClearKey(key);
}

BOOL CSalamanderRegistry::CreateKey(HKEY key, const char* name, HKEY& createdKey)
{
    CALL_STACK_MESSAGE1("CSalamanderRegistry::CreateKey()");
    return ::CreateKey(key, name, createdKey);
}

BOOL CSalamanderRegistry::OpenKey(HKEY key, const char* name, HKEY& openedKey)
{
    CALL_STACK_MESSAGE1("CSalamanderRegistry::OpenKey()");
    return ::OpenKey(key, name, openedKey);
}

void CSalamanderRegistry::CloseKey(HKEY key)
{
    CALL_STACK_MESSAGE1("CSalamanderRegistry::CloseKey()");
    ::CloseKey(key);
}

BOOL CSalamanderRegistry::DeleteKey(HKEY key, const char* name)
{
    CALL_STACK_MESSAGE1("CSalamanderRegistry::DeleteKey()");
    return ::DeleteKey(key, name);
}

BOOL CSalamanderRegistry::GetValue(HKEY key, const char* name, DWORD type, void* buffer, DWORD bufferSize)
{
    SLOW_CALL_STACK_MESSAGE1("CSalamanderRegistry::GetValue()");
    return ::GetValue(key, name, type, buffer, bufferSize);
}

BOOL CSalamanderRegistry::SetValue(HKEY key, const char* name, DWORD type, const void* data, DWORD dataSize)
{
    SLOW_CALL_STACK_MESSAGE1("CSalamanderRegistry::SetValue()");
    return ::SetValue(key, name, type, data, dataSize);
}

BOOL CSalamanderRegistry::DeleteValue(HKEY key, const char* name)
{
    CALL_STACK_MESSAGE1("CSalamanderRegistry::DeleteValue()");
    return ::DeleteValue(key, name);
}

BOOL CSalamanderRegistry::GetSize(HKEY key, const char* name, DWORD type, DWORD& bufferSize)
{
    SLOW_CALL_STACK_MESSAGE3("CSalamanderRegistry::GetSize(, %s, 0x%x, )", name, type);
    return ::GetSize(key, name, type, bufferSize);
}

//
// ****************************************************************************
// CSalamanderPluginEntry
//

BOOL CSalamanderPluginEntry::SetBasicPluginData(const char* pluginName, DWORD functions,
                                                const char* version, const char* copyright,
                                                const char* description, const char* regKeyName,
                                                const char* extensions, const char* fsName)
{
    CALL_STACK_MESSAGE9("CSalamanderPluginEntry::SetBasicPluginData(%s, 0x%X, %s, %s, %s, %s, %s, %s)",
                        pluginName, functions, version, copyright, description, regKeyName, extensions,
                        fsName);

    if (Valid)
    {
        TRACE_E("CSalamanderPluginEntry::SetBasicPluginData(): this method can be called only once!");
        return FALSE;
    }

    BOOL supportPanelView = (functions & FUNCTION_PANELARCHIVERVIEW) != 0;
    BOOL supportPanelEdit = (functions & FUNCTION_PANELARCHIVEREDIT) != 0;
    BOOL supportCustomPack = (functions & FUNCTION_CUSTOMARCHIVERPACK) != 0;
    BOOL supportCustomUnpack = (functions & FUNCTION_CUSTOMARCHIVERUNPACK) != 0;
    BOOL supportConfiguration = (functions & FUNCTION_CONFIGURATION) != 0;
    BOOL supportLoadSave = (functions & FUNCTION_LOADSAVECONFIGURATION) != 0;
    BOOL supportViewer = (functions & FUNCTION_VIEWER) != 0;
    BOOL supportFS = (functions & FUNCTION_FILESYSTEM) != 0;
    BOOL supportDynMenuExt = (functions & FUNCTION_DYNAMICMENUEXT) != 0;

    if (pluginName == NULL || version == NULL || copyright == NULL || description == NULL ||
        supportLoadSave && (regKeyName == NULL || regKeyName[0] == 0) ||
        (supportPanelView || supportPanelEdit) && extensions == NULL ||
        supportFS && fsName == NULL)
    {
        TRACE_E("CSalamanderPluginEntry::SetBasicPluginData(): Invalid parameter (NULL or empty string)!");
        Error = TRUE;
        return FALSE;
    }

    // this is either loading an installed plugin or adding a new plugin,
    // perform a check and update data (a new plugin should always pass the tests)
    if (Plugin->SupportPanelView && !supportPanelView ||
        Plugin->SupportPanelEdit && !supportPanelEdit ||
        Plugin->SupportCustomPack && !supportCustomPack ||
        Plugin->SupportCustomUnpack && !supportCustomUnpack ||
        Plugin->SupportViewer && !supportViewer ||
        Plugin->SupportFS && !supportFS)
    { // downgrading capabilities is not possible ...
        char bufText[MAX_PATH + 200];
        sprintf(bufText, LoadStr(IDS_REINSTALLPLUGIN), Plugin->Name, Plugin->DLLName);
        SalMessageBox(Parent, bufText, LoadStr(IDS_ERRORTITLE), MB_OK | MB_ICONERROR);
        Error = TRUE;
        return FALSE;
    }

    // update data
    Plugin->SupportPanelView = supportPanelView;
    Plugin->SupportPanelEdit = supportPanelEdit;
    Plugin->SupportCustomPack = supportCustomPack;
    Plugin->SupportCustomUnpack = supportCustomUnpack;
    Plugin->SupportConfiguration = supportConfiguration;
    Plugin->SupportLoadSave = supportLoadSave;
    Plugin->SupportViewer = supportViewer;
    Plugin->SupportFS = supportFS;
    Plugin->SupportDynMenuExt = supportDynMenuExt;

    char* s = DupStr(pluginName);
    if (s != NULL)
    {
        free(Plugin->Name);
        Plugin->Name = s;
    }
    s = DupStr(version);
    if (s != NULL)
    {
        free(Plugin->Version);
        Plugin->Version = s;
    }
    Plugin->SalamanderDebug.Init(Plugin->DLLName, Plugin->Version);
    Plugin->SalamanderPasswordManager.Init(Plugin->DLLName);
    s = DupStr(copyright);
    if (s != NULL)
    {
        free(Plugin->Copyright);
        Plugin->Copyright = s;
    }
    s = DupStr((supportPanelView || supportPanelEdit) ? extensions : "");
    if (s != NULL)
    {
        free(Plugin->Extensions);
        Plugin->Extensions = s;
    }
    s = DupStr(description);
    if (s != NULL)
    {
        free(Plugin->Description);
        Plugin->Description = s;
    }
    if (supportLoadSave)
    {
        if (Plugin->RegKeyName[0] == 0)
        { // new plugin with load/save - set a new key name in the registry
            char uniqueKeyName[MAX_PATH];
            Plugins.GetUniqueRegKeyName(uniqueKeyName, regKeyName);
            s = DupStr(uniqueKeyName);
            if (s != NULL)
            {
                free(Plugin->RegKeyName);
                Plugin->RegKeyName = s;
            }
        }
    }
    else // does not support load/save
    {
        s = DupStr("");
        if (s != NULL)
        {
            free(Plugin->RegKeyName);
            Plugin->RegKeyName = s;
        }
    }
    if (Plugin->SupportFS)
    {
        OldFSNames.DestroyMembers();
        OldFSNames.Add(Plugin->FSNames.GetData(), Plugin->FSNames.Count);
        if (OldFSNames.IsGood())
        {
            Plugin->FSNames.DetachMembers(); // strings are now in OldFSNames
            if (!Plugin->FSNames.IsGood())
                Plugin->FSNames.ResetState(); // deletion occurred, nothing else matters

            char uniqueFSName[MAX_PATH];
            Plugins.GetUniqueFSName(uniqueFSName, fsName, NULL, &OldFSNames);
            s = DupStr(uniqueFSName);
            if (s != NULL)
            {
                Plugin->FSNames.Add(s);
                if (!Plugin->FSNames.IsGood()) // cannot happen (adding the first array element), just in case
                {
                    Plugin->FSNames.ResetState();
                    free(s);
                }
            }
            else // cannot use a new unique name, keep at least the old one
            {
                if (OldFSNames.Count > 0)
                {
                    Plugin->FSNames.Add(OldFSNames[0]);
                    if (!Plugin->FSNames.IsGood())
                        Plugin->FSNames.ResetState(); // should not happen, just in case
                    OldFSNames.Detach(0);
                    if (!OldFSNames.IsGood())
                        OldFSNames.ResetState(); // detachment occurred, nothing else matters
                }
            }
        }
        else
        {
            OldFSNames.ResetState();
            int i;
            for (i = Plugin->FSNames.Count - 1; i > 0; i--)
            {
                Plugin->FSNames.Delete(i); // remove all fs-names except the first one
                if (!Plugin->FSNames.IsGood())
                    Plugin->FSNames.ResetState(); // deletion occurred, nothing else matters
            }
        }
    }
    else // does not support FS
    {
        Plugin->FSNames.DestroyMembers();
    }

    Valid = TRUE;
    return TRUE; // data successfully acquired
}

HINSTANCE
CSalamanderPluginEntry::LoadLanguageModule(HWND parent, const char* pluginName)
try
{
    HINSTANCE lang = NULL;
    std::wstring path;
    char errorText[MAX_PATH + 300];

    // Resolve beside the actual loaded W module, including on language fallback.
    std::string slgName(Configuration.LoadedSLGName);
    const auto loadLanguage = [&]() -> HINSTANCE
    {
        DWORD pathError = ERROR_SUCCESS;
        if (!Salamander::TryResolveLanguageModulePath(
                Plugin->GetPluginDLL(), slgName.c_str(), path, pathError))
        {
            SetLastError(pathError);
            return NULL;
        }
        return HANDLES_Q(LoadLibraryW(path.c_str()));
    };

    // first try to load the SLG of the language Salamander is currently running in
    lang = loadLanguage();
    WORD languageID = 0;
    if (lang == NULL || !IsSLGFileValid(Plugin->GetPluginDLL(), lang, languageID, NULL))
    { // the SLG doesn't exist or isn't the expected one (completely different file or at least another version)
        if (lang != NULL)
            HANDLES(FreeLibrary(lang));
        lang = NULL;
        if (Plugin->LastSLGName == NULL ||               // no .slg chosen during the previous plugin load
            _stricmp(slgName.c_str(), Plugin->LastSLGName) == 0) // we already tried this .slg
        {
            if (!Configuration.DoNotDispCantLoadPluginSLG)
            {
                MSGBOXEX_PARAMS params;
                memset(&params, 0, sizeof(params));
                params.HParent = parent;
                params.Flags = MB_OK | MB_ICONERROR;
                params.Caption = pluginName;
                _snprintf_s(errorText, _TRUNCATE, LoadStr(IDS_CANTLOADPLUGINSLG1), slgName.c_str());
                params.Text = errorText;
                params.CheckBoxText = LoadStr(IDS_DONOTSHOWCANTLOADPLUGINSLG);
                params.CheckBoxValue = &Configuration.DoNotDispCantLoadPluginSLG;
                SalMessageBoxEx(&params);
            }
        }
        else // try to load the .slg selected when the plugin was last loaded
        {
            slgName = Plugin->LastSLGName;
            lang = loadLanguage();
            if (lang == NULL || !IsSLGFileValid(Plugin->GetPluginDLL(), lang, languageID, NULL))
            { // the SLG doesn't exist or isn't the expected one (completely different file or at least another version)
                if (lang != NULL)
                    HANDLES(FreeLibrary(lang));
                lang = NULL;
                if (!Configuration.DoNotDispCantLoadPluginSLG2)
                {
                    MSGBOXEX_PARAMS params;
                    memset(&params, 0, sizeof(params));
                    params.HParent = parent;
                    params.Flags = MB_OK | MB_ICONERROR;
                    params.Caption = pluginName;
                    _snprintf_s(errorText, _TRUNCATE, LoadStr(IDS_CANTLOADPLUGINSLG2), slgName.c_str());
                    params.Text = errorText;
                    params.CheckBoxText = LoadStr(IDS_DONOTSHOWCANTLOADPLUGINSLG);
                    params.CheckBoxValue = &Configuration.DoNotDispCantLoadPluginSLG2;
                    SalMessageBoxEx(&params);
                }
            }
        }
        if (lang == NULL) // find all .slg files on the disk for the plugin and let the user choose (if there's more than one .slg)
        {
            char selSLGName[MAX_PATH];
            selSLGName[0] = 0;
            CLanguageSelectorDialog slgDialog(parent, selSLGName, pluginName);
            if (!slgDialog.Initialize(NULL, Plugin->GetPluginDLL()))
            {
                const DWORD error = GetLastError();
                SalMessageBox(parent, GetErrorText(error), pluginName, MB_OK | MB_ICONERROR);
                return NULL;
            }
            if (slgDialog.GetLanguagesCount() == 0)
                SalMessageBox(parent, LoadStr(IDS_PLUGINSLGNOTFOUND), pluginName, MB_OK | MB_ICONERROR);
            else
            {
                if (slgDialog.GetLanguagesCount() == 1)
                    slgDialog.GetSLGName(selSLGName); // if only one language exists, use it
                else
                {
                    if (Configuration.UseAsAltSLGInOtherPlugins &&
                        slgDialog.SLGNameExists(Configuration.AltPluginSLGName))
                    {
                        lstrcpy(selSLGName, Configuration.AltPluginSLGName);
                    }
                    else
                    {
                        if (Configuration.UseAsAltSLGInOtherPlugins) // fallback language is defined but unavailable for this plugin, let the user choose another one
                            Configuration.UseAsAltSLGInOtherPlugins = FALSE;
                        slgDialog.Execute();
                    }
                }
                slgName = selSLGName;
                lang = loadLanguage();
                if (lang == NULL || !IsSLGFileValid(Plugin->GetPluginDLL(), lang, languageID, NULL))
                { // this should theoretically never happen (the dialog verifies the validity of the .SLG module)
                    if (lang != NULL)
                        HANDLES(FreeLibrary(lang));
                    lang = NULL;
                    TRACE_E("CSalamanderPluginEntry::LoadLanguageModule(): unexpected situation: SLG module is invalid!");
                }
            }
        }
    }
    if (Plugin->LastSLGName != NULL)
    {
        free(Plugin->LastSLGName);
        Plugin->LastSLGName = NULL;
    }
    if (lang != NULL)
    {
        if (_stricmp(slgName.c_str(), Configuration.LoadedSLGName) != 0)
            Plugin->LastSLGName = DupStr(slgName.c_str());
        if (Plugin->SalamanderGeneral.LanguageModule == NULL)
            Plugin->SalamanderGeneral.LanguageModule = lang;
        else
        {
            HANDLES(FreeLibrary(lang));
            lang = NULL;
            TRACE_E("CSalamanderPluginEntry::LoadLanguageModule(): you can call this method only once!");
        }
    }
    return lang;
}
catch (const std::bad_alloc&)
{
    SetLastError(ERROR_NOT_ENOUGH_MEMORY);
    return NULL;
}

void CSalamanderPluginEntry::SetPluginHomePageURL(const char* url)
{
    CALL_STACK_MESSAGE2("CSalamanderPluginEntry::SetPluginHomePageURL(%s)", url);
    if (Plugin->PluginHomePageURL != NULL)
        free(Plugin->PluginHomePageURL);
    Plugin->PluginHomePageURL = DupStr(url);
}

BOOL CSalamanderPluginEntry::AddFSName(const char* fsName, int* newFSNameIndex)
{
    CALL_STACK_MESSAGE2("CSalamanderPluginEntry::AddFSName(%s,)", fsName);
    if (fsName == NULL || newFSNameIndex == NULL)
    {
        TRACE_E("CSalamanderPluginEntry::AddFSName(): invalid parameter (NULL)!");
        return FALSE;
    }

    if (!Valid)
    {
        TRACE_E("CSalamanderPluginEntry::AddFSName(): called before SetBasicPluginData()!");
        return FALSE;
    }

    if (!Plugin->SupportFS)
    {
        TRACE_E("CSalamanderPluginEntry::AddFSName(): unexpected call: FUNCTION_FILESYSTEM is not supported by this plugin!");
        return FALSE;
    }

    if (Plugin->FSNames.Count == 0)
    {
        TRACE_E("CSalamanderPluginEntry::AddFSName(): unable to add fs-name, first fs-name is missing!");
        return FALSE;
    }

    char uniqueFSName[MAX_PATH];
    Plugins.GetUniqueFSName(uniqueFSName, fsName, NULL, &OldFSNames);
    char* s = DupStr(uniqueFSName);
    if (s != NULL)
    {
        int i = Plugin->FSNames.Add(s);
        if (!Plugin->FSNames.IsGood())
        {
            Plugin->FSNames.ResetState();
            free(s);
        }
        else
        {
            *newFSNameIndex = i;
            return TRUE;
        }
    }
    return FALSE;
}

//
// ****************************************************************************
// CPluginMenuItem
//

CPluginMenuItem::CPluginMenuItem(int iconIndex, const char* name, DWORD hotKey, DWORD stateMask,
                                 int id, DWORD skillLevel, CPluginMenuItemType type)
{
    Type = type;
    IconIndex = iconIndex;
    if (name != NULL)
        Name = DupStr(name); // on error we will become a separator ;-)
    else
        Name = NULL;
#ifdef _DEBUG
    if (name != NULL && (hotKey & HOTKEY_HINT) == 0)
    {
        // since version 2.5 beta 7 hot keys are supported
        // the hot key must not be part of the text
        char* p = Name;
        while (*p != 0)
        {
            if (*p == '\t')
            {
                if (Configuration.ConfigVersion >= 25) // warn only on newer configurations
                    TRACE_E("Plugin menu item contains hot key (" << name << "). Use the AddMenuItem/'hotKey' parameter instead.");
                *p = 0;
                break;
            }
            p++;
        }
    }
#endif // _DEBUG
    StateMask = stateMask;
    if ((skillLevel & ~MENU_SKILLLEVEL_ALL) != 0 ||
        (skillLevel & MENU_SKILLLEVEL_ALL) == 0)
    {
        TRACE_E("CPluginMenuItem::CPluginMenuItem wrong skillLevel=" << skillLevel);
        // make a correction
        skillLevel = MENU_SKILLLEVEL_ALL;
    }
    SkillLevel = skillLevel;
    ID = id;
    SUID = -1;
    HotKey = hotKey; // no hot key; the user may set one
}

//
// ****************************************************************************
// CPluginData
//

CPluginData::CPluginData(const char* name, const char* dllName, BOOL supportPanelView,
                         BOOL supportPanelEdit, BOOL supportCustomPack, BOOL supportCustomUnpack,
                         BOOL supportConfiguration, BOOL supportLoadSave, BOOL supportViewer,
                         BOOL supportFS, BOOL supportDynMenuExt, const char* version, const char* copyright,
                         const char* description, const char* regKeyName, const char* extensions,
                         TIndirectArray<char>* fsNames, BOOL loadOnStart, char* lastSLGName,
                         const char* pluginHomePageURL)
    : MenuItems(10, 5), Commands(1, 5), FSNames(1, 10), PluginIfaceForFS(NULL, 0),
      PluginIfaceForMenuExt(NULL, 0)
{
    CALL_STACK_MESSAGE20("CPluginData::CPluginData(%s, %s, %d, %d, %d, %d, %d, %d, %d, %d, %d, %s, %s, %s, %s, %s, , %d, %s, %s)",
                         name, dllName, supportPanelView, supportPanelEdit, supportCustomPack,
                         supportCustomUnpack, supportConfiguration, supportLoadSave, supportViewer,
                         supportFS, supportDynMenuExt, version, copyright, description, regKeyName,
                         extensions, loadOnStart, lastSLGName, pluginHomePageURL);
    ArcCacheHaveInfo = FALSE;
    ArcCacheTmpPath = NULL;
    ArcCacheOwnDelete = FALSE;
    ArcCacheCacheCopies = TRUE;
    PluginIcons = NULL;
    PluginIconsGray = NULL;
    PluginDynMenuIcons = NULL;
    PluginIconIndex = -1;
    PluginSubmenuIconIndex = -1;
    ShowSubmenuInPluginsBar = TRUE;
    ThumbnailMasksDisabled = FALSE;
    DynMenuWasAlreadyBuild = FALSE;
    BugReportMessage = NULL;
    BugReportEMail = NULL;
    SubMenu = NULL;
    DLL = NULL;
    BuiltForVersion = 0;
    Name = DupStr(name);
    DLLName = DupStr(dllName);
    Version = DupStr(version);
    Copyright = DupStr(copyright);
    Extensions = DupStr(extensions);
    Description = DupStr(description);
    RegKeyName = DupStr(regKeyName);
    SupportFS = supportFS;
    BOOL lowMem = FALSE;
    if (SupportFS && fsNames != NULL)
    {
        int i;
        for (i = 0; i < fsNames->Count; i++)
        {
            char* s = DupStr(fsNames->At(i));
            if (s != NULL)
            {
                FSNames.Add(s);
                if (!FSNames.IsGood())
                {
                    free(s);
                    break;
                }
            }
            else
            {
                lowMem = TRUE;
                break;
            }
        }
    }
    LastSLGName = (lastSLGName == NULL || lastSLGName[0] == 0) ? NULL : DupStr(lastSLGName);
    PluginHomePageURL = pluginHomePageURL != NULL ? DupStr(pluginHomePageURL) : NULL;
    if (Name == NULL || DLLName == NULL || Version == NULL || Copyright == NULL ||
        Description == NULL || RegKeyName == NULL || Extensions == NULL ||
        !FSNames.IsGood() || lowMem ||
        lastSLGName != NULL && lastSLGName[0] != 0 && LastSLGName == NULL)
    {
        if (Name != NULL)
            free(Name);
        if (DLLName != NULL)
            free(DLLName);
        if (Version != NULL)
            free(Version);
        if (Copyright != NULL)
            free(Copyright);
        if (Extensions != NULL)
            free(Extensions);
        if (Description != NULL)
            free(Description);
        if (RegKeyName != NULL)
            free(RegKeyName);
        if (!FSNames.IsGood())
            FSNames.ResetState();
        FSNames.DestroyMembers();
        if (!FSNames.IsGood())
            FSNames.ResetState();
        if (LastSLGName != NULL)
            free(LastSLGName);
        if (PluginHomePageURL != NULL)
            free(PluginHomePageURL);
        Extensions = Name = DLLName = Version = Copyright = Description = RegKeyName =
            LastSLGName = PluginHomePageURL = NULL;
    }
    SalamanderDebug.Init(DLLName, Version);
    SalamanderPasswordManager.Init(DLLName);
    SupportPanelView = supportPanelView;
    SupportPanelEdit = supportPanelEdit;
    SupportCustomPack = supportCustomPack;
    SupportCustomUnpack = supportCustomUnpack;
    SupportConfiguration = supportConfiguration;
    SupportLoadSave = supportLoadSave;
    SupportViewer = supportViewer;
    SupportDynMenuExt = supportDynMenuExt;
    LoadOnStart = loadOnStart;
    ChDrvMenuFSItemName = NULL;
    ChDrvMenuFSItemVisible = TRUE;
    ChDrvMenuFSItemIconIndex = -1;
    ShouldUnload = FALSE;
    ShouldRebuildMenu = FALSE;
#ifdef _DEBUG
    OpenedFSCounter = 0;
    OpenedPDCounter = 0;
#endif // _DEBUG
    OpenPackDlg = FALSE;
    PackDlgDelFilesAfterPacking = 0;
    OpenUnpackDlg = FALSE;
    UnpackDlgUnpackMask = NULL;
    PluginIsNethood = FALSE;
    PluginUsesPasswordManager = FALSE;
    IconOverlaysCount = 0;
    IconOverlays = NULL;
}

CPluginData::~CPluginData()
{
    CALL_STACK_MESSAGE1("CPluginData::~CPluginData()");
#ifdef _DEBUG
    if (OpenedFSCounter != 0)
    {
        TRACE_E("OpenedFSCounter is " << OpenedFSCounter << " - mismatch in calls to CloseFS().");
    }
    if (OpenedPDCounter != 0)
    {
        TRACE_E("OpenedPDCounter is " << OpenedPDCounter << " - mismatch in calls to ReleasePluginDataInterface().");
    }
#endif // _DEBUG
    if (PluginIface.NotEmpty())
        PluginIface.Release(NULL, TRUE);
    if (DLL != NULL)
    {
        TRACE_E("CPluginData::~CPluginData(): unexpected situation (2)!");
        HANDLES(FreeLibrary(DLL));
    }
    if (Name != NULL)
        free(Name);
    if (DLLName != NULL)
        free(DLLName);
    if (Version != NULL)
        free(Version);
    if (Copyright != NULL)
        free(Copyright);
    if (Extensions != NULL)
        free(Extensions);
    if (Description != NULL)
        free(Description);
    if (RegKeyName != NULL)
        free(RegKeyName);
    FSNames.DestroyMembers();
    if (ChDrvMenuFSItemName != NULL)
        free(ChDrvMenuFSItemName);
    if (BugReportMessage != NULL)
        free(BugReportMessage);
    if (BugReportEMail != NULL)
        free(BugReportEMail);
    if (LastSLGName != NULL)
        free(LastSLGName);
    if (PluginHomePageURL != NULL)
        free(PluginHomePageURL);
    if (ArcCacheTmpPath != NULL)
        free(ArcCacheTmpPath);
    if (UnpackDlgUnpackMask != NULL)
        free(UnpackDlgUnpackMask);
    if (PluginIcons != NULL)
        delete PluginIcons;
    if (PluginIconsGray != NULL)
        delete PluginIconsGray;
    if (PluginDynMenuIcons != NULL)
    {
        TRACE_E("CPluginData::~CPluginData(): PluginDynMenuIcons is not NULL, please contact Petr Solin");
        delete PluginDynMenuIcons;
    }
    if (IconOverlaysCount != 0 || IconOverlays != NULL)
        TRACE_E("CPluginData::~CPluginData(): IconOverlaysCount is not 0 or IconOverlays is not NULL, please contact Petr Solin");
}

BOOL CPluginData::InitDLL(HWND parent, BOOL quiet, BOOL waitCursor, BOOL showUnsupOnX64, BOOL releaseDynMenuIcons)
{
    CALL_STACK_MESSAGE8("CPluginData::InitDLL(0x%p, %d, %d, %d, %d) (%s v. %s)",
                        parent, quiet, waitCursor, showUnsupOnX64,
                        releaseDynMenuIcons, DLLName, Version);

    char bufText[MAX_PATH + 200];

#ifdef _WIN64 // FIXME_X64_WINSCP - this probably needs a different solution... (ignoring missing WinSCP in the x64 version of Salamander)
    const char* pluginNameEN;
    if (IsPluginUnsupportedOnX64(DLLName, &pluginNameEN))
    {
        if (showUnsupOnX64) // inform the user this plugin is available only in the 32-bit version (x86)
        {
            _snprintf_s(bufText, _TRUNCATE, LoadStr(IDS_PLUGINISX86ONLY), Name == NULL || Name[0] == 0 ? pluginNameEN : Name);
            SalMessageBox(parent, bufText, LoadStr(IDS_INFOTITLE), MB_OK | MB_ICONINFORMATION);
        }
        return FALSE;
    }
#endif // _WIN64

    if (DLL == NULL && IsGood())
    {
        BOOL refreshUNCRootPaths = FALSE;

        // DLLName is a legacy setting, not storage for the resolved W path.
        const char* s = DLLName;
        std::wstring modulePath;
        DWORD loadError = ERROR_SUCCESS;
        BOOL pathReady = FALSE;
        try
        {
            pathReady = Salamander::TryResolvePluginModulePath(
                HInstance, DLLName, modulePath, loadError);
        }
        catch (const std::bad_alloc&)
        {
            loadError = ERROR_NOT_ENOUGH_MEMORY;
        }

        // load the DLL
        HCURSOR oldCur;
        if (waitCursor)
            oldCur = SetCursor(LoadCursor(NULL, IDC_WAIT));
        if (pathReady)
        {
            DLL = HANDLES(LoadLibraryW(modulePath.c_str()));
            loadError = GetLastError();
        }
        if (waitCursor)
            SetCursor(oldCur);
        if (DLL == NULL) // error
        {
            _snprintf_s(bufText, _TRUNCATE, LoadStr(IDS_UNABLETOLOADPLUGIN), Name, s, GetErrorText(loadError));
            if (!quiet)
                SalMessageBox(parent, bufText, LoadStr(IDS_ERRORTITLE), MB_OK | MB_ICONERROR);
        }
        else // connect to the DLL
        {
            FSalamanderPluginEntry entry = (FSalamanderPluginEntry)GetProcAddress(DLL, "SalamanderPluginEntry"); // plugin entry point
            if (entry != NULL)
            {
#ifdef _DEBUG
                // The legacy heap reporter still accepts only a bounded ACP
                // diagnostic path. This buffer is never used to load a file.
                char diagnosticPath[MAX_PATH];
                const DWORD length = GetModuleFileNameA(DLL, diagnosticPath, _countof(diagnosticPath));
                if (length != 0 && length < _countof(diagnosticPath))
                    AddModuleWithPossibleMemoryLeaks(diagnosticPath);
                else
                    TRACE_E("Plugin path cannot fit the legacy heap-reporting diagnostic buffer.");
#endif // _DEBUG

                // variables for detecting features that "upgrade" (FALSE->TRUE)
                BOOL supportPanelView = SupportPanelView;
                BOOL supportPanelEdit = SupportPanelEdit;
                BOOL supportCustomPack = SupportCustomPack;
                BOOL supportCustomUnpack = SupportCustomUnpack;
                BOOL supportViewer = SupportViewer;

                CSalamanderPluginEntry salamander(parent, (CPluginData*)this);
                // build the flag returned via CSalamanderPluginEntry::GetLoadInformation()
                salamander.AddLoadInfo(Plugins.LoadInfoBase); // base (none/auto-install/new-plugins.ver)
                                                              //        if (LoadOnStart) salamander.AddLoadInfo(LOADINFO_LOADONSTART);  // "load on start" flag

                // Remove commands inherited from the previous load (the array will be empty 99.9% of the time)
                Commands.DestroyMembers();

                // drop icon overlays (just in case; it should already be empty)
                ReleaseIconOverlays();

                // clear the disk-cache settings for the archiver; we must obtain them again
                ArcCacheHaveInfo = FALSE;
                if (ArcCacheTmpPath != NULL)
                    free(ArcCacheTmpPath);
                ArcCacheTmpPath = NULL;
                ArcCacheOwnDelete = FALSE;
                ArcCacheCacheCopies = TRUE;

                FSalamanderPluginGetReqVer getReqVer = (FSalamanderPluginGetReqVer)GetProcAddress(DLL, "SalamanderPluginGetReqVer"); // plugin function
                BuiltForVersion = -1;                                                                                                // -1 = plugin built for a version older than 2.5 beta 2 (does not export "SalamanderPluginGetReqVer")
                if (getReqVer != NULL && (BuiltForVersion = getReqVer()) >= PLUGIN_REQVER)
                {
                    FSalamanderPluginGetSDKVer getSDKVer = (FSalamanderPluginGetSDKVer)GetProcAddress(DLL, "SalamanderPluginGetSDKVer"); // plugin function
                    if (getSDKVer != NULL)                                                                                               // if the plugin exports this function, it likely wants to increase BuiltForVersion (it presents itself as old for compatibility with older Salamander versions, but wants to use newer services when running with newer Salamander versions)
                    {
                        int verSDK = getSDKVer();
                        if (BuiltForVersion <= verSDK)
                            BuiltForVersion = verSDK;
                        else
                            TRACE_E("CPluginData::InitDLL(): nonsense: SalamanderPluginGetSDKVer() returns older version than SalamanderPluginGetReqVer()");
                    }
                }
                BOOL oldVer = BuiltForVersion < PLUGIN_REQVER;
                if (!oldVer)
                {
                    if (PluginHomePageURL != NULL)
                    { // delete the plugin URL only just before calling the entry point so it does not disappear if plugin loading fails because the plugin is too old (the user can use the URL to obtain a newer plugin version)
                        free(PluginHomePageURL);
                        PluginHomePageURL = NULL;
                    }

                    BOOL oldPluginIsNethood = PluginIsNethood;
                    BOOL oldPluginUsesPasswordManager = PluginUsesPasswordManager;
                    PluginIsNethood = FALSE;
                    PluginUsesPasswordManager = FALSE;

                    EnterPlugin(); // for the plugin entry point
                    Plugins.EnterDataCS();
                    PluginIface.Init((CPluginInterfaceAbstract*)-1, BuiltForVersion); // so SetFlagLoadOnSalamanderStart can be used from the entry point
                    Plugins.LeaveDataCS();
                    SalamanderGeneral.Init((CPluginInterfaceAbstract*)-1); // so SetFlagLoadOnSalamanderStart can be used from the entry point

                    // !!! VOLANI ENTRY-POINTU plug-inu !!!
                    CPluginInterfaceAbstract* resIface = entry(&salamander);

                    Plugins.EnterDataCS();
                    PluginIface.Init(resIface, BuiltForVersion);
                    Plugins.LeaveDataCS();
                    LeavePlugin();
                    SalamanderGeneral.Init(PluginIface.GetInterface());

                    if (!PluginIface.NotEmpty())
                    {
                        PluginIsNethood = oldPluginIsNethood; // when the entry point fails, we restore the original value
                        PluginUsesPasswordManager = oldPluginUsesPasswordManager;
                    }
                    else
                    {
                        if (PluginIsNethood != oldPluginIsNethood)
                            refreshUNCRootPaths = TRUE;
                    }
                }
                else // probably unnecessary, just to be safe
                {
                    Plugins.EnterDataCS();
                    PluginIface.Init(NULL, 0);
                    Plugins.LeaveDataCS();
                    SalamanderGeneral.Init(NULL);
                }

                if (!oldVer && PluginIface.NotEmpty() && salamander.DataValid())
                { // pull interfaces of other plugin parts
                    PluginIfaceForArchiver.Init(PluginIface.GetInterfaceForArchiver());
                    PluginIfaceForViewer.Init(PluginIface.GetInterfaceForViewer());
                    PluginIfaceForMenuExt.Init(PluginIface.GetInterfaceForMenuExt(), BuiltForVersion);
                    PluginIfaceForFS.Init(PluginIface.GetInterfaceForFS(), BuiltForVersion);
                    PluginIfaceForThumbLoader.Init(PluginIface.GetInterfaceForThumbLoader(), DLLName, Version);
                }
                else // clear the other parts of the plugin interface as well
                {
                    if (salamander.ShowError() && oldVer) // old version and it has not been reported yet...
                    {
                        if (Name == NULL || Name[0] == 0)
                            _snprintf_s(bufText, _TRUNCATE, LoadStr(IDS_OLDPLUGINVERSION2), s);
                        else
                            _snprintf_s(bufText, _TRUNCATE, LoadStr(IDS_OLDPLUGINVERSION), Name, s);
                        if (!quiet)
                            SalMessageBox(parent, bufText, LoadStr(IDS_ERRORTITLE), MB_OK | MB_ICONERROR);
                    }

                    PluginIfaceForArchiver.Init(NULL);
                    PluginIfaceForViewer.Init(NULL);
                    PluginIfaceForMenuExt.Init(NULL, 0);
                    PluginIfaceForFS.Init(NULL, 0);
                    PluginIfaceForThumbLoader.Init(NULL, NULL, NULL);
                }

                BOOL archiverOK = (!SupportPanelView && !SupportPanelEdit && !SupportCustomPack &&
                                       !SupportCustomUnpack ||
                                   PluginIfaceForArchiver.NotEmpty());
                BOOL viewerOK = !SupportViewer || PluginIfaceForViewer.NotEmpty();
                // menuExtOK cannot be determined - if the menu extension interface is unavailable, menu items will not be added
                BOOL FSOK = !SupportFS || PluginIfaceForFS.NotEmpty();

                if (!oldVer && PluginIface.NotEmpty() && salamander.DataValid() &&
                    archiverOK && viewerOK && FSOK)
                {
                    supportPanelView = (!supportPanelView && SupportPanelView);
                    supportPanelEdit = (!supportPanelEdit && SupportPanelEdit);
                    supportCustomPack = (!supportCustomPack && SupportCustomPack);
                    supportCustomUnpack = (!supportCustomUnpack && SupportCustomUnpack);
                    supportViewer = (!supportViewer && SupportViewer);

                    BOOL loaded = FALSE;
                    if (SupportLoadSave) // if load/save from registry is supported, perform it
                    {
                        LoadSaveToRegistryMutex.Enter();
                        HKEY hSal;
                        if (SALAMANDER_ROOT_REG != NULL &&
                            OpenKey(HKEY_CURRENT_USER, SALAMANDER_ROOT_REG, hSal))
                        {
                            HKEY actKey;
                            if (OpenKey(hSal, SALAMANDER_PLUGINSCONFIG, actKey))
                            {
                                HKEY regKey;
                                if (OpenKey(actKey, RegKeyName, regKey))
                                {
                                    CSalamanderRegistry registry;
                                    {
                                        CALL_STACK_MESSAGE3("1.PluginIface.LoadConfiguration(, ,) (%s v. %s)", DLLName, Version);
                                        PluginIface.LoadConfiguration(parent, regKey, &registry);
                                    }
                                    loaded = TRUE;
                                    CloseKey(regKey);
                                }
                                CloseKey(actKey);
                            }
                            CloseKey(hSal);
                        }
                        LoadSaveToRegistryMutex.Leave();
                    }
                    // if the registry load did not occur, load default values
                    if (!loaded)
                    {
                        CSalamanderRegistry registry;
                        {
                            CALL_STACK_MESSAGE3("2.PluginIface.LoadConfiguration(, ,) (%s v. %s)", DLLName, Version);
                            PluginIface.LoadConfiguration(parent, NULL, &registry);
                        }
                    }

                    ThumbnailMasks.SetMasksString(""); // remove masks for the thumbnail loader; only the new ones apply
                    ThumbnailMasksDisabled = FALSE;
                    if (PluginIcons != NULL)
                    {
                        delete PluginIcons; // discard the bitmap with icons; only the new one applies
                        PluginIcons = NULL;
                    }
                    if (PluginIconsGray != NULL)
                    {
                        delete PluginIconsGray; // discard the bitmap with icons; only the new one applies
                        PluginIconsGray = NULL;
                    }
                    if (PluginDynMenuIcons != NULL)
                        TRACE_E("CPluginData::InitDLL(): PluginDynMenuIcons is not NULL, please contact Petr Solin");
                    ReleasePluginDynMenuIcons(); // if it happens to exist, remove it; it is unnecessary
                    PluginIconIndex = -1;        // clear the icon index; only the new one applies
                    PluginSubmenuIconIndex = -1; // clear the icon index; only the new one applies
                    //j.r. we will not overwrite this value; it was set in the constructor or by user changes
                    //     and set when reading the plugin configuration
                    //ShowSubmenuInPluginsBar = FALSE;  // remove the toolbar button; it will appear again only if the plugin requests it...

                    // instead of destroying it, we back up the old array
                    TIndirectArray<CPluginMenuItem> oldMenuItems(max(1, MenuItems.Count), 1); // copy of the menu for hot key synchronization
                    if (!SupportDynMenuExt)                                                   // dynamic menus are not created in Connect, so we leave it for later
                    {
                        oldMenuItems.Add(MenuItems.GetData(), MenuItems.Count); // if the copy fails, IsGood() will return FALSE
                        if (oldMenuItems.IsGood())
                            MenuItems.DetachMembers(); // destroy them only after synchronization
                        else
                            MenuItems.DestroyMembers(); // discard all menu items; only the new ones apply
                    }

                    // remove the FS command from the change-drive menu; only the new one applies
                    if (ChDrvMenuFSItemName != NULL)
                        free(ChDrvMenuFSItemName);
                    ChDrvMenuFSItemName = NULL;
                    ChDrvMenuFSItemIconIndex = -1;

                    CSalamanderConnect salConnect(Plugins.GetIndexJustForConnect(this), supportCustomPack, supportCustomUnpack,
                                                  supportPanelView, supportPanelEdit, supportViewer);
                    {
                        CALL_STACK_MESSAGE3("PluginIface.Connect(,) (%s v. %s)", DLLName, Version);
                        PluginIface.Connect(parent, &salConnect); // call the plugin's Connect
                        if (!SupportDynMenuExt)
                            HotKeysMerge(&oldMenuItems); // synchronize hot keys
                        HotKeysEnsureIntegrity();        // prevent conflicts with Salamander or another plugin
                    }
                    if (oldMenuItems.IsGood())
                        oldMenuItems.DestroyMembers(); // we can now discard the old array

                    if (SupportDynMenuExt)
                    {
                        BuildMenu(parent, TRUE);
                        if (releaseDynMenuIcons)
                            ReleasePluginDynMenuIcons(); // this object is unnecessary (for the next menu display everything is loaded again)
                    }
                }
                else
                {
                    if (PluginIface.NotEmpty())
                    {
                        if (!archiverOK)
                        {
                            TRACE_E("The plugin didn't provide interface for archiver (see GetInterfaceForArchiver).");
                        }
                        if (!viewerOK)
                        {
                            TRACE_E("The plugin didn't provide interface for viewer (see GetInterfaceForViewer).");
                        }
                        if (!FSOK)
                        {
                            TRACE_E("The plugin didn't provide interface for file-system (see GetInterfaceForFS).");
                        }
                        {
                            CALL_STACK_MESSAGE3("PluginIface.Release(,) (%s v. %s)", DLLName, Version);
                            PluginIface.Release(parent, TRUE);
                        }
                        Plugins.EnterDataCS();
                        PluginIface.Init(NULL, 0);
                        Plugins.LeaveDataCS();
                        PluginIfaceForArchiver.Init(NULL);
                        PluginIfaceForViewer.Init(NULL);
                        PluginIfaceForMenuExt.Init(NULL, 0);
                        PluginIfaceForFS.Init(NULL, 0);
                        PluginIfaceForThumbLoader.Init(NULL, NULL, NULL);
                        SalamanderGeneral.Init(NULL);
                    }
                    SalamanderGeneral.Clear();
                    HANDLES(FreeLibrary(DLL));
                    DLL = NULL;
                    BuiltForVersion = 0;

                    // clear icon overlays (if the plugin even managed to set them)
                    ReleaseIconOverlays();

                    if (!oldVer && salamander.ShowError())
                    { // the plugin is the correct version, but SetBasicPluginData was not called
                        if (Name == NULL || Name[0] == 0)
                            _snprintf_s(bufText, _TRUNCATE, LoadStr(IDS_PLUGININVALID2), s);
                        else
                            _snprintf_s(bufText, _TRUNCATE, LoadStr(IDS_PLUGININVALID), Name, s);
                        if (!quiet)
                            SalMessageBox(parent, bufText, LoadStr(IDS_ERRORTITLE), MB_OK | MB_ICONERROR);
                    }
                }
            }
            else // the plugin does not have a Salamander Plugin Entry Point ...
            {
                HANDLES(FreeLibrary(DLL));
                DLL = NULL;

                _snprintf_s(bufText, _TRUNCATE, LoadStr(IDS_UNABLETOFINDPLUGINENTRY), s);
                if (!quiet)
                    SalMessageBox(parent, bufText, LoadStr(IDS_ERRORTITLE), MB_OK | MB_ICONERROR);
            }
        }
        // inform the main window about the plugin load
        if (DLL != NULL)
            MainWindow->OnPluginsStateChanged();

        if (refreshUNCRootPaths && MainWindow != NULL &&
            MainWindow->LeftPanel != NULL && MainWindow->RightPanel != NULL)
        { // the return value of CPlugins::GetFirstNethoodPluginFSName() changed - it affects UNC root paths (whether an up-dir exists or not); refresh needed
            if (MainWindow->LeftPanel->Is(ptDisk) && IsUNCRootPath(MainWindow->LeftPanel->GetPath()))
            {
                HANDLES(EnterCriticalSection(&TimeCounterSection));
                int t1 = MyTimeCounter++;
                HANDLES(LeaveCriticalSection(&TimeCounterSection));
                PostMessage(MainWindow->LeftPanel->HWindow, WM_USER_REFRESH_DIR, 0, t1);
            }
            if (MainWindow->RightPanel->Is(ptDisk) && IsUNCRootPath(MainWindow->RightPanel->GetPath()))
            {
                HANDLES(EnterCriticalSection(&TimeCounterSection));
                int t1 = MyTimeCounter++;
                HANDLES(LeaveCriticalSection(&TimeCounterSection));
                PostMessage(MainWindow->RightPanel->HWindow, WM_USER_REFRESH_DIR, 0, t1);
            }
            if ((MainWindow->LeftPanel->Is(ptDisk) || MainWindow->LeftPanel->Is(ptZIPArchive)) &&
                IsUNCPath(MainWindow->LeftPanel->GetPath()) &&
                MainWindow->LeftPanel->DirectoryLine != NULL)
            {
                MainWindow->LeftPanel->DirectoryLine->BuildHotTrackItems();
            }
            if ((MainWindow->RightPanel->Is(ptDisk) || MainWindow->RightPanel->Is(ptZIPArchive)) &&
                IsUNCPath(MainWindow->RightPanel->GetPath()) &&
                MainWindow->RightPanel->DirectoryLine != NULL)
            {
                MainWindow->RightPanel->DirectoryLine->BuildHotTrackItems();
            }
            PostMessage(MainWindow->HWindow, WM_USER_DRIVES_CHANGE, 0, 0);
        }
    }
    return DLL != NULL;
}

void CPluginData::GetDisplayName(char* buf, int bufSize)
{
    const char* add = LoadStr(IDS_PLUGINSUFFIX);
    int l = (int)strlen(add);
    if (l + 1 < bufSize)
    {
        lstrcpyn(buf, Name, bufSize - l);
        lstrcpyn(buf + strlen(buf), add, l + 1);
    }
    else
    {
        if (bufSize > 0)
            buf[0] = 0;
    }
}

void CPluginData::AddMenuItem(int iconIndex, const char* name, DWORD hotKey, int id, BOOL callGetState,
                              DWORD state_or, DWORD state_and, DWORD skillLevel,
                              CPluginMenuItemType type)
{
    CALL_STACK_MESSAGE12("CPluginData::AddMenuItem(%d, %s, %u, %d, %d, 0x%X, 0x%X, 0x%X, %d) (%s v. %s)",
                         iconIndex, name, hotKey, id, callGetState, state_or, state_and,
                         skillLevel, (int)type, DLLName, Version);
    DWORD state = 0;
    if (callGetState)
        state = -1;
    else
    {
        if (name != NULL)                                               // not a separator
            state = ((state_or & 0x7FFF) << 16) | (state_and & 0x7FFF); // ensure it never produces -1 (0xFFFFFFFF)
        else
            id = 0; // separators don't have an 'id' unless 'callGetState' is TRUE
    }
    if (type == pmitEndSubmenu)
    {
        name = NULL;
        state = 0;
        id = 0;
        skillLevel = MENU_SKILLLEVEL_ALL;
    }
    if (name == NULL)
        iconIndex = -1;
    //  if (type == pmitStartSubmenu && state != -1) id = 0;  // Petr: I don't know why this was here; anyway Shift+F1 for a disabled submenu is the only way I know (e.g. FTP Client/Transfer Mode)
    CPluginMenuItem* item = new CPluginMenuItem(iconIndex, name, hotKey, state, id, skillLevel, type);
    if (item != NULL)
    {
        MenuItems.Add(item);
        if (MenuItems.IsGood())
            item = NULL;
        else
            MenuItems.ResetState();
    }
    else
        TRACE_E(LOW_MEMORY);
    if (item != NULL)
        delete item;
}

BOOL CPluginData::GetMenuItemHotKey(int id, WORD* hotKey, char* hotKeyText, int hotKeyTextSize)
{
    int i;
    for (i = 0; i < MenuItems.Count; i++)
    {
        CPluginMenuItem* item = MenuItems[i];
        if (item->ID == id)
        {
            if (hotKey != NULL)
                *hotKey = HOTKEY_GET(item->HotKey);
            if (hotKeyText != NULL)
            {
                char buff[200];
                GetHotKeyText(HOTKEY_GET(item->HotKey), buff);
                lstrcpyn(hotKeyText, buff, hotKeyTextSize);
            }
            return TRUE;
        }
    }
    return FALSE;
}

void CPluginData::ClearSUID()
{
    int i;
    for (i = 0; i < MenuItems.Count; i++)
        MenuItems[i]->SUID = -1;
}

BOOL CPluginData::Remove(HWND parent, int index, BOOL canDelPluginRegKey)
{
    CALL_STACK_MESSAGE6("CPluginData::Remove(0x%p, %d, %d) (%s v. %s)",
                        parent, index, canDelPluginRegKey, DLLName, Version);
    BOOL unloaded = !GetLoaded();
    if (!unloaded)
    {
        if (MainWindow == NULL || MainWindow->CanUnloadPlugin(parent, PluginIface.GetInterface()))
        {
            // the plugin may unload: let it delete any remaining temp files from the disk cache
            CPluginInterfaceAbstract* unloadedPlugin = PluginIface.GetInterface();
            DeleteManager.PluginMayBeUnloaded(parent, this);

            // the plugin is no longer used by Salamander; it can be unloaded
            if (PluginIface.Release(parent, FALSE))
                unloaded = TRUE; // will be unloaded and can be removed
            else
            {
                char buf[MAX_PATH + 100];
                sprintf(buf, LoadStr(IDS_PLUGINFORCEUNLOAD), Name);
                if (SalMessageBox(parent, buf, LoadStr(IDS_QUESTION), MB_YESNO | MB_ICONQUESTION) == IDYES)
                {
                    PluginIface.Release(parent, TRUE);
                    unloaded = TRUE; // will be unloaded and can be removed
                }
            }
            if (unloaded)
            {
                // unload SPL+SLG and clean up the interfaces
                SalamanderGeneral.Clear();
                if (DLL != NULL)
                    HANDLES(FreeLibrary(DLL));
                DLL = NULL;
                BuiltForVersion = 0;
                Plugins.EnterDataCS();
                PluginIface.Init(NULL, 0);
                Plugins.LeaveDataCS();
                PluginIfaceForArchiver.Init(NULL);
                PluginIfaceForViewer.Init(NULL);
                PluginIfaceForMenuExt.Init(NULL, 0);
                PluginIfaceForFS.Init(NULL, 0);
                PluginIfaceForThumbLoader.Init(NULL, NULL, NULL);
                SalamanderGeneral.Init(NULL);

                // remove its icon overlays when unloading the plugin
                ReleaseIconOverlays();

                // disconnect the unloaded plugin from the delete manager and the disk cache
                DeleteManager.PluginWasUnloaded(this, unloadedPlugin);
            }
        }
    }

    if (unloaded)
    {
        // adjust "file viewer" - delete the records related to this plugin + measures due to the shift of the Plugins array
        CViewerMasks* viewerMasks;
        MainWindow->EnterViewerMasksCS();
        int k;
        for (k = 0; k < 2; k++)
        {
            if (k == 0)
                viewerMasks = MainWindow->ViewerMasks;
            else
                viewerMasks = MainWindow->AltViewerMasks;
            int i;
            for (i = 0; i < viewerMasks->Count; i++)
            {
                int type = viewerMasks->At(i)->ViewerType;
                if (type < 0) // neither external nor internal -> plugin viewer
                {
                    type = -type - 1;
                    if (type == index)
                        viewerMasks->Delete(i--); // this plugin -> delete record
                    else
                    {
                        if (type > index) // the Plugins array shifts -> decrease 'type' by one
                        {
                            type--;
                            viewerMasks->At(i)->ViewerType = -type - 1;
                        }
                    }
                }
            }
        }
        MainWindow->LeaveViewerMasksCS();

        // adjust "custom pack" - delete the records related to this plugin + measures due to the shift of the Plugins array
        int i;
        for (i = 0; i < PackerConfig.GetPackersCount(); i++)
        {
            int type = PackerConfig.GetPackerType(i);
            if (type != CUSTOMPACKER_EXTERNAL) // not external
            {
                type = -type - 1;
                if (type == index)
                    PackerConfig.DeletePacker(i--); // this plugin -> delete record
                else
                {
                    if (type > index) // the Plugins array shifts, so decrease 'type' by one
                    {
                        type--;
                        PackerConfig.SetPackerType(i, -type - 1);
                    }
                }
            }
        }

        // adjust "custom unpack" - delete the records related to this plugin + measures due to the shift of the Plugins array
        for (i = 0; i < UnpackerConfig.GetUnpackersCount(); i++)
        {
            int type = UnpackerConfig.GetUnpackerType(i);
            if (type != CUSTOMUNPACKER_EXTERNAL) // not external
            {
                type = -type - 1;
                if (type == index)
                    UnpackerConfig.DeleteUnpacker(i--); // this plugin -> delete record
                else
                {
                    if (type > index) // the Plugins array shifts, so decrease 'type' by one
                    {
                        type--;
                        UnpackerConfig.SetUnpackerType(i, -type - 1);
                    }
                }
            }
        }

        // adjust "panel view/edit" - modify or remove records related to this plugin
        // and handle shifting of the Plugins array
        for (i = 0; i < PackerFormatConfig.GetFormatsCount(); i++)
        {
            BOOL usePack = PackerFormatConfig.GetUsePacker(i);
            int pack;
            if (usePack)
                pack = PackerFormatConfig.GetPackerIndex(i);
            int unpack = PackerFormatConfig.GetUnpackerIndex(i);
            BOOL removePack = FALSE;
            BOOL removeUnpack = FALSE;
            if (unpack < 0) // not an external "view"
            {
                unpack = -unpack - 1;
                if (unpack == index)
                    removeUnpack = TRUE; // this plugin -> delete record
                else
                {
                    if (unpack > index) // the Plugins array shifts -> decrease 'unpack' by one
                    {
                        unpack--;
                        PackerFormatConfig.SetUnpackerIndex(i, -unpack - 1);
                    }
                }
            }
            if (usePack && pack < 0) // not an external "edit"
            {
                pack = -pack - 1;
                if (pack == index)
                    removePack = TRUE; // this plugin -> delete record
                else
                {
                    if (pack > index) // the Plugins array shifts, so decrease 'pack' by one
                    {
                        pack--;
                        PackerFormatConfig.SetPackerIndex(i, -pack - 1);
                    }
                }
            }

            if (removePack || removeUnpack) // find a replacement for "view" and/or "edit"
            {
                // we will search for an archiver that supports "view" and/or "edit" for some of the extensions
                int newView, newEdit;
                BOOL viewFound, editFound;
                Plugins.FindViewEdit(PackerFormatConfig.GetExt(i), index, viewFound, newView, editFound, newEdit);
                if (newView < 0 && -newView - 1 > index)
                    newView++; // the Plugins array shifts -> adjustment needed
                if (newEdit < 0 && -newEdit - 1 > index)
                    newEdit++; // the Plugins array shifts -> adjustment needed

                if (removeUnpack) // need to replace "view"
                {
                    if (viewFound)
                        PackerFormatConfig.SetUnpackerIndex(i, newView); // use new "view"
                    else
                        PackerFormatConfig.DeleteFormat(i--); // cannot work without "view"
                }
                if (removePack &&                 // need to replace "edit"
                    (!removeUnpack || viewFound)) // record was not deleted
                {
                    if (editFound)
                        PackerFormatConfig.SetPackerIndex(i, newEdit); // use new "edit"
                    else
                        PackerFormatConfig.SetUsePacker(i, FALSE); // no "edit"
                }
            }
        }
        PackerFormatConfig.BuildArray();

        if (SupportLoadSave && canDelPluginRegKey) // if the plugin supports loading/saving configuration and we can delete its registry key (this is not an import of configuration from an older Salamander version)
        {                                          // try to open the private registry key; if successful, delete it, it's no longer needed
            BOOL shouldDelete = FALSE;
            LoadSaveToRegistryMutex.Enter();
            HKEY salamander;
            if (SALAMANDER_ROOT_REG != NULL &&
                OpenKey(HKEY_CURRENT_USER, SALAMANDER_ROOT_REG, salamander))
            {
                HKEY actKey;
                if (OpenKey(salamander, SALAMANDER_PLUGINSCONFIG, actKey))
                {
                    HKEY regKey;
                    if (OpenKey(actKey, RegKeyName, regKey))
                    {
                        shouldDelete = TRUE;
                        CloseKey(regKey);
                    }
                    CloseKey(actKey);
                }
                CloseKey(salamander);
            }
            if (shouldDelete)
            {
                if (SALAMANDER_ROOT_REG != NULL &&
                    CreateKey(HKEY_CURRENT_USER, SALAMANDER_ROOT_REG, salamander)) // ensure write permissions
                {
                    HKEY actKey;
                    if (CreateKey(salamander, SALAMANDER_PLUGINSCONFIG, actKey))
                    {
                        HKEY regKey;
                        if (CreateKey(actKey, RegKeyName, regKey))
                        {
                            ClearKey(regKey);
                            CloseKey(regKey);
                        }
                        DeleteKey(actKey, RegKeyName);
                        CloseKey(actKey);
                    }
                    CloseKey(salamander);
                }
            }
            LoadSaveToRegistryMutex.Leave();
        }
        return TRUE;
    }
    ThumbnailMasksDisabled = FALSE; // removal was interrupted
    return FALSE;
}

void CPluginData::Save(HWND parent, HKEY regKeyConfig)
{
    CALL_STACK_MESSAGE5("CPluginData::Save(0x%p, 0x%p) (%s v. %s)", parent, regKeyConfig, DLLName, Version);
    if (SupportLoadSave && InitDLL(parent))
    {
        HKEY regKey;
        if (CreateKey(regKeyConfig, RegKeyName, regKey))
        {
            CSalamanderRegistry registry;
            PluginIface.SaveConfiguration(parent, regKey, &registry);
            CloseKey(regKey);
        }
    }
}

void CPluginData::Configuration(HWND parent)
{
    CALL_STACK_MESSAGE4("CPluginData::Configuration(0x%p) (%s v. %s)", parent, DLLName, Version);
    if (InitDLL(parent))
    {
        PluginIface.Configuration(parent);
    }
}

void CPluginData::Event(int event, DWORD param)
{
    CALL_STACK_MESSAGE4("CPluginData::Event(%d,) (%s v. %s)", event, DLLName, Version);
    if (GetLoaded() && PluginIface.NotEmpty()) // call only if the plugin is loaded (just a "notification")
    {
        PluginIface.Event(event, param);
    }
}

void CPluginData::ClearHistory(HWND parent)
{
    CALL_STACK_MESSAGE3("CPluginData::ClearHistory() (%s v. %s)", DLLName, Version);
    if (InitDLL(parent))
    {
        PluginIface.ClearHistory(parent);
    }
}

void CPluginData::AcceptChangeOnPathNotification(const char* path, BOOL includingSubdirs)
{
    CALL_STACK_MESSAGE3("CPluginData::AcceptChangeOnPathNotification() (%s v. %s)", DLLName, Version);
    if (GetLoaded() && PluginIface.NotEmpty()) // call only if the plugin is loaded (just a "notification")
    {
        PluginIface.AcceptChangeOnPathNotification(path, includingSubdirs);
    }
}

void CPluginData::PasswordManagerEvent(HWND parent, int event)
{
    CALL_STACK_MESSAGE4("CPluginData::PasswordManagerEvent(, %d) (%s v. %s)", event, DLLName, Version);
    if (GetLoaded() && PluginUsesPasswordManager) // in case the plugin has stopped using the Password Manager (did not call SetPluginUsesPasswordManager())
        PluginIface.PasswordManagerEvent(parent, event);
}

void CPluginData::About(HWND parent)
{
    CALL_STACK_MESSAGE4("CPluginData::About(0x%p) (%s v. %s)", parent, DLLName, Version);
    if (InitDLL(parent))
    {
        PluginIface.About(parent);
    }
}

void CPluginData::CallLoadOrSaveConfiguration(BOOL load,
                                              FSalLoadOrSaveConfiguration loadOrSaveFunc,
                                              void* param)
{ // called from the plugin (no need to print DLLName + Version)
    CALL_STACK_MESSAGE2("CPluginData::CallLoadOrSaveConfiguration(%d, ,)", load);
    if (load) // load
    {
        BOOL loaded = FALSE;
        if (SupportLoadSave) // if load/save from registry is supported
        {
            LoadSaveToRegistryMutex.Enter();
            HKEY salamander;
            if (SALAMANDER_ROOT_REG != NULL &&
                OpenKey(HKEY_CURRENT_USER, SALAMANDER_ROOT_REG, salamander))
            {
                HKEY actKey;
                if (OpenKey(salamander, SALAMANDER_PLUGINSCONFIG, actKey))
                {
                    HKEY regKey;
                    if (OpenKey(actKey, RegKeyName, regKey)) // try to open the plugin's private key
                    {
                        CSalamanderRegistry registry;
                        {
                            CALL_STACK_MESSAGE1("1.CPluginData::CallLoadOrSaveConfiguration::loadOrSaveFunc()");
                            loadOrSaveFunc(load, regKey, &registry, param);
                        }
                        loaded = TRUE;
                        CloseKey(regKey);
                    }
                    CloseKey(actKey);
                }
                CloseKey(salamander);
            }
            LoadSaveToRegistryMutex.Leave();
        }

        // otherwise load the default configuration
        if (!loaded)
        {
            CSalamanderRegistry registry;
            {
                CALL_STACK_MESSAGE1("2.CPluginData::CallLoadOrSaveConfiguration::loadOrSaveFunc()");
                loadOrSaveFunc(load, NULL, &registry, param);
            }
        }
    }
    else // save
    {
        if (SupportLoadSave) // otherwise there is nowhere to save
        {
            LoadSaveToRegistryMutex.Enter();
            HKEY salamander;
            if (SALAMANDER_ROOT_REG != NULL &&
                OpenKeyAux(NULL, HKEY_CURRENT_USER, SALAMANDER_ROOT_REG, salamander)) // check whether the Salamander key exists at all (otherwise nothing is saved)
            {                                                                         // OpenKeyAux, because we do not want a Load Configuration message
                CloseKeyAux(salamander);
                if (CreateKey(HKEY_CURRENT_USER, SALAMANDER_ROOT_REG, salamander))
                {
                    BOOL cfgIsOK = TRUE;
                    BOOL deleteSALAMANDER_SAVE_IN_PROGRESS = !IsSetSALAMANDER_SAVE_IN_PROGRESS;
                    if (deleteSALAMANDER_SAVE_IN_PROGRESS)
                    {
                        DWORD saveInProgress = 1;
                        if (GetValueAux(NULL, salamander, SALAMANDER_SAVE_IN_PROGRESS, REG_DWORD, &saveInProgress, sizeof(DWORD)))
                        {                    // GetValueAux, because we do not want a Load Configuration message box
                            cfgIsOK = FALSE; // corrupted configuration; saving won't fix it (not all data is stored)
                            TRACE_E("CPluginData::CallLoadOrSaveConfiguration(): unable to save configuration, configuration key in registry is corrupted, plugin: " << Name);
                        }
                        else
                        {
                            saveInProgress = 1;
                            SetValue(salamander, SALAMANDER_SAVE_IN_PROGRESS, REG_DWORD, &saveInProgress, sizeof(DWORD));
                            IsSetSALAMANDER_SAVE_IN_PROGRESS = TRUE;
                        }
                    }
                    if (cfgIsOK)
                    {
                        HKEY actKey;
                        if (CreateKey(salamander, SALAMANDER_PLUGINSCONFIG, actKey))
                        {
                            HKEY regKey;
                            if (CreateKey(actKey, RegKeyName, regKey))
                            {
                                CSalamanderRegistry registry;
                                {
                                    CALL_STACK_MESSAGE1("3.CPluginData::CallLoadOrSaveConfiguration::loadOrSaveFunc()");
                                    loadOrSaveFunc(load, regKey, &registry, param);
                                }
                                CloseKey(regKey);
                            }
                            CloseKey(actKey);
                        }
                        if (deleteSALAMANDER_SAVE_IN_PROGRESS)
                        {
                            DeleteValue(salamander, SALAMANDER_SAVE_IN_PROGRESS);
                            IsSetSALAMANDER_SAVE_IN_PROGRESS = FALSE;
                        }
                    }
                    CloseKey(salamander);
                }
            }
            LoadSaveToRegistryMutex.Leave();
        }
    }
}

BOOL CPluginData::Unload(HWND parent, BOOL ask)
{
    CALL_STACK_MESSAGE5("CPluginData::Unload(0x%p, %d) (%s v. %s)", parent, ask, DLLName, Version);
    BOOL ret = FALSE;
    if (DLL != NULL)
    {
        if (MainWindow == NULL || MainWindow->CanUnloadPlugin(parent, PluginIface.GetInterface()))
        { // the plugin is no longer used by Salamander; it can be unloaded
            char buf[MAX_PATH + 300];
            BOOL skipUnload = FALSE;
            if (SupportLoadSave && ::Configuration.AutoSave)
            { // ask if the user wants to save configuration when "save on exit" is on
                sprintf(buf, LoadStr(IDS_PLUGINSAVECONFIG), Name);
                if (!ask || SalMessageBox(parent, buf, LoadStr(IDS_QUESTION), MB_YESNO | MB_ICONQUESTION) == IDYES)
                {
                    LoadSaveToRegistryMutex.Enter();
                    BOOL salKeyDoesNotExist = FALSE;
                    HKEY salamander;
                    if (SALAMANDER_ROOT_REG != NULL &&
                        OpenKeyAux(NULL, HKEY_CURRENT_USER, SALAMANDER_ROOT_REG, salamander)) // check whether the Salamander key exists at all (otherwise nothing is saved)
                    {                                                                         // OpenKeyAux because we do not want a Load Configuration message
                        CloseKeyAux(salamander);
                        if (CreateKey(HKEY_CURRENT_USER, SALAMANDER_ROOT_REG, salamander))
                        {
                            BOOL cfgIsOK = TRUE;
                            BOOL deleteSALAMANDER_SAVE_IN_PROGRESS = !IsSetSALAMANDER_SAVE_IN_PROGRESS;
                            if (deleteSALAMANDER_SAVE_IN_PROGRESS)
                            {
                                DWORD saveInProgress = 1;
                                if (GetValueAux(NULL, salamander, SALAMANDER_SAVE_IN_PROGRESS, REG_DWORD, &saveInProgress, sizeof(DWORD)))
                                {                    // GetValueAux because we do not want a Load Configuration message
                                    cfgIsOK = FALSE; // corrupted configuration; saving won't fix it (not all data is stored)
                                    salKeyDoesNotExist = TRUE;
                                    TRACE_E("CPluginData::Unload(): unable to save configuration, configuration key in registry is corrupted, plugin: " << Name);
                                }
                                else
                                {
                                    saveInProgress = 1;
                                    SetValue(salamander, SALAMANDER_SAVE_IN_PROGRESS, REG_DWORD, &saveInProgress, sizeof(DWORD));
                                    IsSetSALAMANDER_SAVE_IN_PROGRESS = TRUE;
                                }
                            }
                            if (cfgIsOK)
                            {
                                HKEY actKey;
                                if (CreateKey(salamander, SALAMANDER_PLUGINSCONFIG, actKey))
                                {
                                    Save(parent, actKey);
                                    CloseKey(actKey);
                                }
                                if (deleteSALAMANDER_SAVE_IN_PROGRESS)
                                {
                                    DeleteValue(salamander, SALAMANDER_SAVE_IN_PROGRESS);
                                    IsSetSALAMANDER_SAVE_IN_PROGRESS = FALSE;
                                }
                            }
                            CloseKey(salamander);
                        }
                        else
                            salKeyDoesNotExist = TRUE;
                    }
                    else
                        salKeyDoesNotExist = TRUE;
                    LoadSaveToRegistryMutex.Leave();

                    if (ask && salKeyDoesNotExist)
                    {
                        sprintf(buf, LoadStr(IDS_PLUGINSAVEFAILED), Name);
                        skipUnload = SalMessageBox(parent, buf, LoadStr(IDS_QUESTION),
                                                   MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDNO;
                    }
                }
                if (GlobalSaveWaitWindow != NULL)
                    GlobalSaveWaitWindow->SetProgressPos(++GlobalSaveWaitWindowProgress);
            }

            if (!skipUnload && PluginIface.NotEmpty())
            {
                // the plugin may unload: let it delete any remaining temp files from the disk cache
                CPluginInterfaceAbstract* unloadedPlugin = PluginIface.GetInterface();
                DeleteManager.PluginMayBeUnloaded(parent, this);

                if (PluginIface.Release(parent, CriticalShutdown) || CriticalShutdown)
                    ret = TRUE;
                else
                {
                    sprintf(buf, LoadStr(IDS_PLUGINFORCEUNLOAD), Name);
                    if (SalMessageBox(parent, buf, LoadStr(IDS_QUESTION), MB_YESNO | MB_ICONQUESTION) == IDYES)
                    {
                        PluginIface.Release(parent, TRUE);
                        ret = TRUE;
                    }
                }

                if (ret)
                {
                    // unload SPL+SLG and clean up the interfaces
                    SalamanderGeneral.Clear();
                    if (DLL != NULL)
                        HANDLES(FreeLibrary(DLL));
                    DLL = NULL;
                    BuiltForVersion = 0;
                    Plugins.EnterDataCS();
                    PluginIface.Init(NULL, 0);
                    Plugins.LeaveDataCS();
                    PluginIfaceForArchiver.Init(NULL);
                    PluginIfaceForViewer.Init(NULL);
                    PluginIfaceForMenuExt.Init(NULL, 0);
                    PluginIfaceForFS.Init(NULL, 0);
                    PluginIfaceForThumbLoader.Init(NULL, NULL, NULL);
                    SalamanderGeneral.Init(NULL);

                    // when unloading the plugin, remove its icon overlays
                    ReleaseIconOverlays();

                    // disconnect the unloaded plugin from the delete manager and the disk cache
                    DeleteManager.PluginWasUnloaded(this, unloadedPlugin);
                }
            }
        }
        ThumbnailMasksDisabled = FALSE; // unloading completed (we can safely allow the plugin to load again)
    }
    return ret;
}

BOOL CPluginData::GetMenuItemStateType(int pluginIndex, int menuItemIndex, MENU_ITEM_INFO* mii)
{
    CPluginMenuItem* item = MenuItems[menuItemIndex];

    DWORD mask = GetMaskForMenuItems(pluginIndex);

    if (item->StateMask == -1) // should the item’s state be queried directly from the plugin?
    {
        DWORD state = 0;
        if (PluginIfaceForMenuExt.NotEmpty())
            state = PluginIfaceForMenuExt.GetMenuItemState(item->ID, mask);
        else
            TRACE_E("PluginIfaceForMenuExt is not initialized!");

        //    if (state & MENU_ITEM_STATE_HIDDEN) hidden = TRUE;
        if (state & MENU_ITEM_STATE_ENABLED)
            mii->State = 0;
        else
            mii->State = MENU_STATE_GRAYED;
        if (state & MENU_ITEM_STATE_CHECKED)
        {
            mii->State |= MENU_STATE_CHECKED;
            if (state & MENU_ITEM_STATE_RADIO)
                mii->Type |= MENU_TYPE_RADIOCHECK;
        }
    }
    else // the item state is computed from the AND and OR masks
    {
        if ((mask & HIWORD(item->StateMask)) != 0 &&                     // OR mask
            (mask & LOWORD(item->StateMask)) == LOWORD(item->StateMask)) // AND mask
        {
            mii->State = 0;
        }
        else
        {
            mii->State = MENU_STATE_GRAYED;
        }
    }
    return (mii->State != MENU_STATE_GRAYED);
}

void CPluginData::AddMenuItemsToSubmenuAux(CMenuPopup* menu, int& i, int count, DWORD mask)
{
    CALL_STACK_MESSAGE4("CPluginData::AddMenuItemsToSubmenuAux(, %d, %d, 0x%X)", i, count, mask);
    char buff[500];
    for (; i < MenuItems.Count; i++)
    {
        CPluginMenuItem* item = MenuItems[i];
        if (item->Type == pmitEndSubmenu)
            return; // return from the submenu
        BOOL skipSubMenu = FALSE;
        if (item->SkillLevel & CfgSkillLevelToMenu(::Configuration.SkillLevel)) // apply skill-level menu filtering
        {
            BOOL hidden = FALSE;
            MENU_ITEM_INFO mi;
            if (item->Name == NULL) // separator or failed allocation of the start-submenu name
            {
                if (item->Type == pmitStartSubmenu)
                    skipSubMenu = TRUE; // failed to allocate start-submenu name: insert separator and skip the rest of the submenu
                mi.Mask = MENU_MASK_TYPE | MENU_MASK_SKILLLEVEL;
                mi.Type = MENU_TYPE_SEPARATOR;
                mi.SkillLevel = 0;
                if (item->SkillLevel & MENU_SKILLLEVEL_BEGINNER)
                    mi.SkillLevel |= MENU_LEVEL_BEGINNER;
                if (item->SkillLevel & MENU_SKILLLEVEL_INTERMEDIATE)
                    mi.SkillLevel |= MENU_LEVEL_INTERMEDIATE;
                if (item->SkillLevel & MENU_SKILLLEVEL_ADVANCED)
                    mi.SkillLevel |= MENU_LEVEL_ADVANCED;
                if (item->StateMask == -1) // should the visibility of the separator be queried directly from the plugin?
                {
                    DWORD state = PluginIfaceForMenuExt.GetMenuItemState(item->ID, mask);

                    if (state & MENU_ITEM_STATE_HIDDEN)
                        hidden = TRUE;
                }
            }
            else // regular menu item or submenu
            {
                mi.Mask = MENU_MASK_TYPE | MENU_MASK_STATE | MENU_MASK_ID |
                          MENU_MASK_STRING | MENU_MASK_SKILLLEVEL | MENU_MASK_IMAGEINDEX |
                          (item->Type == pmitStartSubmenu ? MENU_MASK_SUBMENU : 0);
                mi.Type = MENU_TYPE_STRING;
                lstrcpyn(buff, item->Name, 400);
                mi.String = buff;

                if (HOTKEY_GET(item->HotKey) != 0)
                {
                    // if we have a hint in the text, remove it
                    if ((item->HotKey & HOTKEY_HINT) != 0)
                    {
                        char* p = buff;
                        while (*p != 0)
                        {
                            if (*p == '\t')
                            {
                                *p = 0;
                                break;
                            }
                            p++;
                        }
                    }

                    strcat(buff, "\t");
                    GetHotKeyText(LOWORD(item->HotKey), buff + strlen(buff));
                }
                mi.ImageIndex = item->IconIndex;
                mi.SkillLevel = 0;
                if (item->SkillLevel & MENU_SKILLLEVEL_BEGINNER)
                    mi.SkillLevel |= MENU_LEVEL_BEGINNER;
                if (item->SkillLevel & MENU_SKILLLEVEL_INTERMEDIATE)
                    mi.SkillLevel |= MENU_LEVEL_INTERMEDIATE;
                if (item->SkillLevel & MENU_SKILLLEVEL_ADVANCED)
                    mi.SkillLevel |= MENU_LEVEL_ADVANCED;
                if (item->StateMask == -1) // should the item’s state be queried directly from the plugin?
                {
                    DWORD state = PluginIfaceForMenuExt.GetMenuItemState(item->ID, mask);

                    if (state & MENU_ITEM_STATE_HIDDEN)
                        hidden = TRUE;
                    if (state & MENU_ITEM_STATE_ENABLED)
                        mi.State = 0;
                    else
                        mi.State = MENU_STATE_GRAYED;
                    if (state & MENU_ITEM_STATE_CHECKED)
                    {
                        mi.State |= MENU_STATE_CHECKED;
                        if (state & MENU_ITEM_STATE_RADIO)
                            mi.Type |= MENU_TYPE_RADIOCHECK;
                    }
                }
                else // the item state is computed from the AND and OR masks
                {
                    if ((mask & HIWORD(item->StateMask)) != 0 &&                     // OR mask
                        (mask & LOWORD(item->StateMask)) == LOWORD(item->StateMask)) // AND mask
                    {
                        mi.State = 0;
                    }
                    else
                    {
                        mi.State = MENU_STATE_GRAYED;
                    }
                }

                mi.ID = Plugins.LastSUID;      // another unique number within Salamander (SUID)
                item->SUID = Plugins.LastSUID; // remember which SUID was assigned
                if (Plugins.LastSUID < CM_PLUGINCMD_MAX)
                    Plugins.LastSUID++; // generate another SUID
                else
                    TRACE_E("Too much commands in plugins.");

                if (item->Type == pmitStartSubmenu && !hidden) // populate the submenu
                {
                    mi.SubMenu = new CMenuPopup();
                    if ((mi.State & MENU_STATE_GRAYED) == 0 && mi.SubMenu != NULL)
                    {
                        i++;
                        AddMenuItemsToSubmenuAux((CMenuPopup*)mi.SubMenu, i, 0, mask);
                        if (i >= MenuItems.Count)
                            TRACE_E("CPluginData::AddMenuItemsToSubmenuAux(): missing symbol of end of submenu - see CSalamanderConnectAbstract::AddSubmenuEnd()");
                    }
                    else
                    {
                        if (mi.SubMenu == NULL)
                        {
                            mi.Mask &= ~MENU_MASK_SUBMENU; // we turn the submenu into a normal item; nothing else can be done (it will run command number 0, hopefully that’s not a problem…)
                            TRACE_E(LOW_MEMORY);
                        }
                        skipSubMenu = TRUE; // submenu could not be allocated or is disabled - skip it
                    }
                }
            }
            if (!hidden)
            {
                if (!menu->InsertItem(count++, TRUE, &mi) && (mi.Mask & MENU_MASK_SUBMENU) && mi.SubMenu != NULL)
                    delete mi.SubMenu;
            }
            else
                skipSubMenu = TRUE; // item hidden due to the hidden state
        }
        else
            skipSubMenu = TRUE; // item hidden due to skill level

        if (skipSubMenu && item->Type == pmitStartSubmenu)
        { // if this is a submenu, skip its nested items and submenus (they will not be touched at all)
            int level = 1;
            for (i++; i < MenuItems.Count; i++)
            {
                CPluginMenuItemType type = MenuItems[i]->Type;
                if (type == pmitStartSubmenu)
                    level++;
                else
                {
                    if (type == pmitEndSubmenu && --level == 0)
                        break; // end of submenu reached
                }
            }
        }
    }
}

DWORD
CPluginData::GetMaskForMenuItems(int index)
{
    DWORD mask = Plugins.StateCache.ActualStateMask;
    if (index == Plugins.StateCache.ActiveUnpackerIndex || index == Plugins.StateCache.ActivePackerIndex)
    {
        mask |= MENU_EVENT_THIS_PLUGIN_ARCH;
    }
    if (index == Plugins.StateCache.NonactiveUnpackerIndex || index == Plugins.StateCache.NonactivePackerIndex)
    {
        mask |= MENU_EVENT_TARGET_THIS_PLUGIN_ARCH;
    }
    if (index == Plugins.StateCache.ActiveFSIndex)
        mask |= MENU_EVENT_THIS_PLUGIN_FS;
    if (index == Plugins.StateCache.NonactiveFSIndex)
        mask |= MENU_EVENT_TARGET_THIS_PLUGIN_FS;
    if (index == Plugins.StateCache.FileUnpackerIndex || index == Plugins.StateCache.FilePackerIndex)
    {
        mask |= MENU_EVENT_ARCHIVE_FOCUSED;
    }
    return mask;
}

void CPluginData::InitMenuItems(HWND parent, int index, CMenuPopup* menu)
{
    CALL_STACK_MESSAGE4("CPluginData::InitMenuItems(, %d, ) (%s v. %s)", index, DLLName, Version);
    int count = menu->GetItemCount();
    if (count == 0) // submenu needs to be initialized
    {

    CHECK_MENU_AGAIN:

        BOOL ok = TRUE;
        if (SupportDynMenuExt) // dynamic menu: rebuild it, if it changes to a static one when the plugin loads, we will check it below
        {
            if (GetLoaded())
                BuildMenu(parent, FALSE); // already loaded -> rebuild the menu manually
            else
                InitDLL(parent, FALSE, TRUE, TRUE, FALSE); // not loaded -> the menu will rebuild itself during the plugin load
            if (!GetLoaded() || SupportDynMenuExt && !PluginIfaceForMenuExt.NotEmpty())
                ok = FALSE;
            else
            {
                if (SupportDynMenuExt && MenuItems.Count == 0)
                    TRACE_I("Plugin has dynamic menu which is empty (unexpected situation). We will not open submenu.");
            }
        }
        // static menu: determine whether there is a reason to load the plugin (item state obtained via
        // GetMenuItemState) and also whether the plugin returns PluginIfaceForMenuExt in that case (required)
        if (ok && !SupportDynMenuExt)
        {
            DWORD mask = GetMaskForMenuItems(index);
            int i;
            for (i = 0; i < MenuItems.Count; i++)
            {
                CPluginMenuItem* item = MenuItems[i];
                BOOL skipSubMenu = FALSE;
                if (item->SkillLevel & CfgSkillLevelToMenu(::Configuration.SkillLevel)) // apply the skill-level reduction to the menu
                {
                    if (item->StateMask == -1)
                    {
                        if (GetLoaded()) // if already loaded, check whether we have the menu extension interface
                        {
                            if (!PluginIfaceForMenuExt.NotEmpty())
                                TRACE_E("Plugin has menu with items whose state is determined by calling CPluginInterfaceForMenuExtAbstract::GetMenuItemState so it must have menu extension interface (see CPluginInterfaceAbstract::GetInterfaceForMenuExt).");
                        }
                        else // the DLL will load -> menu items will be updated, full test must run again
                        {
                            if (InitDLL(parent))
                                goto CHECK_MENU_AGAIN;
                        }
                        ok = GetLoaded() && PluginIfaceForMenuExt.NotEmpty();
                        break;
                    }
                    else
                    {
                        if ((mask & HIWORD(item->StateMask)) == 0 ||                     // OR mask
                            (mask & LOWORD(item->StateMask)) != LOWORD(item->StateMask)) // AND mask
                        {                                                                // disabled item
                            skipSubMenu = TRUE;
                        }
                    }
                }
                else
                    skipSubMenu = TRUE; // item hidden due to skill level

                if (skipSubMenu && item->Type == pmitStartSubmenu)
                { // if this is a submenu, skip its nested items and submenus (they will not be touched at all)
                    int level = 1;
                    for (i++; i < MenuItems.Count; i++)
                    {
                        CPluginMenuItemType type = MenuItems[i]->Type;
                        if (type == pmitStartSubmenu)
                            level++;
                        else
                        {
                            if (type == pmitEndSubmenu && --level == 0)
                                break; // end of submenu found
                        }
                    }
                }
            }
        }

        if (ok)
        {
            int i = 0;
            DWORD mask = GetMaskForMenuItems(index); // if the plugin was loaded, something may have changed
            AddMenuItemsToSubmenuAux(menu, i, count, mask);
            if (i < MenuItems.Count)
                TRACE_E("CPluginData::InitMenuItems(): superfluous symbol of end of submenu - see CSalamanderConnectAbstract::AddSubmenuEnd()");
        }
    }
}

// Only an explicitly negotiated W callback can consume an unsafe legacy
// selection. Keep all strings owned by the host for the synchronous call;
// never pass panel row aliases or expose CFileData across this new ABI.
static int WINAPI UnicodeMenuDialogError(HWND parent, DWORD flags, const WCHAR* file,
                                         const char* error, const char* title)
{
    return DialogError(parent, flags, "", error, title, file);
}
static int WINAPI UnicodeMenuDialogOverwrite(HWND parent, DWORD flags, const WCHAR* first,
                                             const char* firstData, const WCHAR* second, const char* secondData)
{
    return DialogOverwrite(parent, flags, "", firstData, "", secondData, first, second);
}
static int WINAPI UnicodeMenuDialogQuestion(HWND parent, DWORD flags, const WCHAR* file,
                                            const char* question, const char* title)
{
    return DialogQuestion(parent, flags, "", question, title, file);
}
int CompareUnicodeFileText(const WCHAR*, int, const WCHAR*, int, BOOL);
static int WINAPI UnicodeMenuCompareNames(const WCHAR* a, DWORD na, const WCHAR* b, DWORD nb, BOOL ignoreCase)
{
    if (na > INT_MAX || nb > INT_MAX) return 0;
    return CompareUnicodeFileText(a, static_cast<int>(na), b, static_cast<int>(nb), ignoreCase);
}

BOOL CPluginData::TryExecuteUnicodeMenuItem(CFilesWindow* panel, HWND parent,
                                           int id, DWORD eventMask, BOOL& unselect)
{
    if (!panel || !panel->Is(ptDisk) || !InitDLL(parent) || !PluginIfaceForMenuExt.NotEmpty())
        return FALSE;
    const auto query = reinterpret_cast<SalamanderSdk::QueryUnicodeMenu>(
        GetProcAddress(DLL, SalamanderSdk::UnicodeMenuExportName));
    if (!query)
        return FALSE;

    struct CallScope
    {
        CallScope() { EnterPlugin(); }
        ~CallScope() { LeavePlugin(); }
    } scope;
    SalamanderSdk::UnicodeMenuV1 extension{};
    SalamanderSdk::UnicodeMenuV2 extension2{};
    const bool useV2 = SalamanderSdk::NegotiateUnicodeMenuV2(
        reinterpret_cast<SalamanderSdk::QueryUnicodeMenuV2>(query), extension2) &&
        extension2.CanExecuteMenuItemW(id);
    if (!useV2 && (!SalamanderSdk::NegotiateUnicodeMenuV1(query, extension) ||
        !extension.CanExecuteMenuItemW(id)))
        return FALSE;

    try
    {
        const std::wstring root = panel->GetDiskPathW();
        if (root.empty() || !panel->Dirs || !panel->Files)
            return FALSE;
        const int selected = panel->GetSelCount();
        if (selected < 0)
            return FALSE;
        const int count = selected ? selected : 1;
        std::vector<int> indexes(static_cast<size_t>(count));
        if (selected)
        {
            if (panel->GetSelItems(count, indexes.data()) != count)
                return FALSE;
        }
        else
            indexes[0] = panel->GetCaretIndex();

        // Allocate all slots first so no vector reallocation invalidates the
        // borrowed pointers assembled for the callback.
        std::vector<std::wstring> names(static_cast<size_t>(count));
        std::vector<SalamanderSdk::UnicodeMenuItemV1> items(static_cast<size_t>(count));
        for (int i = 0; i < count; ++i)
        {
            const int row = indexes[i];
            if (row < 0)
                return FALSE;
            const bool dir = row < panel->Dirs->Count;
            const int offset = dir ? row : row - panel->Dirs->Count;
            auto* entries = dir ? panel->Dirs : panel->Files;
            if (offset >= entries->Count)
                return FALSE;
            const auto& entry = entries->At(offset);
            auto& name = names[i];
            if (!panel->UnicodeDiskNames.TryGetRow(entry.Name, name) ||
                name.empty() || name == L"." || name == L".." ||
                name.find_first_of(L"\\/:") != std::wstring::npos)
                return FALSE;
            items[i].Name = name.c_str();
            items[i].IsDirectory = dir ? TRUE : FALSE;
        }

        const SalamanderSdk::UnicodeMenuSelectionV1 selection{
            static_cast<DWORD>(sizeof(SalamanderSdk::UnicodeMenuSelectionV1)),
            root.c_str(), static_cast<DWORD>(count), items.data()};
        static const SalamanderSdk::UnicodeMenuServicesV2 services{
            sizeof(SalamanderSdk::UnicodeMenuServicesV2), UnicodeMenuDialogError,
            UnicodeMenuDialogOverwrite, UnicodeMenuDialogQuestion, UnicodeMenuCompareNames};
        const SalamanderSdk::UnicodeMenuSelectionV2 selection2{selection, &services};
        // No ABI exception is permitted. Even if a third-party callback
        // violates the contract, the outer caller must never replay it.
        try
        {
            unselect = useV2 ? extension2.ExecuteMenuItemW(parent, id, eventMask, &selection2) :
                extension.ExecuteMenuItemW(parent, id, eventMask, &selection);
        }
        catch (...)
        {
            unselect = FALSE;
            TRACE_E("Unicode menu callback threw across the plugin ABI");
        }
        return TRUE; // callback invoked: never attempt the ANSI path
    }
    catch (const std::bad_alloc&)
    {
        // No complete snapshot means no command. The caller retains the
        // existing refusal dialog. Plugins must not throw across the ABI.
        return FALSE;
    }
}

BOOL CPluginData::ExecuteMenuItem(CFilesWindow* panel, HWND parent, int index, int suid, BOOL& unselect)
{
    CALL_STACK_MESSAGE5("CPluginData::ExecuteMenuItem(, , %d, %d, ) (%s v. %s)", index, suid, DLLName, Version);
    unselect = FALSE;
    for (int item = 0; item < MenuItems.Count; ++item)
        if (MenuItems[item]->SUID == suid &&
            TryExecuteUnicodeMenuItem(panel, parent, MenuItems[item]->ID,
                                      GetMaskForMenuItems(index), unselect))
        {
            Plugins.SetLastPlgCmd(DLLName, MenuItems[item]->ID);
            return TRUE;
        }
    if (panel != NULL && panel->HasUnsupportedLegacyPluginSelection())
    {
        for (int i = 0; i < MenuItems.Count; ++i)
            if (MenuItems[i]->SUID == suid)
            {
                const int command = MenuItems[i]->ID;
                if (TryExecuteUnicodeMenuItem(panel, parent, command,
                                              GetMaskForMenuItems(index), unselect))
                {
                    Plugins.SetLastPlgCmd(DLLName, command);
                    return TRUE;
                }
                break;
            }
        SalMessageBox(parent, "The legacy plugin interface cannot safely handle "
                      "this Unicode filename or long directory. No plugin command "
                      "was started.", LoadStr(IDS_ERRORTITLE), MB_OK | MB_ICONWARNING);
        return TRUE;
    }
    int id;
    int i;
    for (i = 0; i < MenuItems.Count; i++)
    {
        if (MenuItems[i]->SUID == suid) // comparing the menu item's SUID with the executed command
        {
            id = MenuItems[i]->ID;
            if (InitDLL(parent) && PluginIfaceForMenuExt.NotEmpty())
            {
                DWORD mask = GetMaskForMenuItems(index);
                CSalamanderForOperations sm(panel);
                unselect = PluginIfaceForMenuExt.ExecuteMenuItem(&sm, parent, id, mask);
            }
            Plugins.SetLastPlgCmd(DLLName, id); // save last command
            return TRUE;
        }
    }
    return FALSE;
}

BOOL CPluginData::ExecuteMenuItem2(CFilesWindow* panel, HWND parent, int index, int id, BOOL& unselect)
{
    CALL_STACK_MESSAGE5("CPluginData::ExecuteMenuItem2(, , %d, %d, ) (%s v. %s)", index, id, DLLName, Version);
    unselect = FALSE;
    if (TryExecuteUnicodeMenuItem(panel, parent, id, GetMaskForMenuItems(index), unselect))
    {
        Plugins.SetLastPlgCmd(DLLName, id);
        return TRUE;
    }
    if (panel != NULL && panel->HasUnsupportedLegacyPluginSelection())
    {
        for (int i = 0; i < MenuItems.Count; ++i)
            if (MenuItems[i]->ID == id &&
                TryExecuteUnicodeMenuItem(panel, parent, id,
                                          GetMaskForMenuItems(index), unselect))
            {
                Plugins.SetLastPlgCmd(DLLName, id);
                return TRUE;
            }
        SalMessageBox(parent, "The legacy plugin interface cannot safely handle "
                      "this Unicode filename or long directory. No plugin command "
                      "was started.", LoadStr(IDS_ERRORTITLE), MB_OK | MB_ICONWARNING);
        return TRUE;
    }
    int i;
    for (i = 0; i < MenuItems.Count; i++)
    {
        if (MenuItems[i]->ID == id) // comparing the menu item's ID with the executed command
        {
            if (PluginIfaceForMenuExt.NotEmpty())
            {
                DWORD mask = GetMaskForMenuItems(index);
                CSalamanderForOperations sm(panel);
                unselect = PluginIfaceForMenuExt.ExecuteMenuItem(&sm, parent, id, mask);
            }
            else
                TRACE_E("PluginIfaceForMenuExt is not initialized!");
            Plugins.SetLastPlgCmd(DLLName, id); // save last command
            return TRUE;
        }
    }
    return FALSE;
}

BOOL CPluginData::HelpForMenuItem(HWND parent, int index, int suid, BOOL& helpDisplayed)
{
    CALL_STACK_MESSAGE5("CPluginData::HelpForMenuItem(, %d, %d, ) (%s v. %s)", index, suid, DLLName, Version);
    helpDisplayed = FALSE;
    int id;
    int i;
    for (i = 0; i < MenuItems.Count; i++)
    {
        if (MenuItems[i]->SUID == suid) // compare the menu item's SUID with the invoked command
        {
            id = MenuItems[i]->ID;
            if (InitDLL(parent) && PluginIfaceForMenuExt.NotEmpty())
                helpDisplayed = PluginIfaceForMenuExt.HelpForMenuItem(parent, id);
            return TRUE;
        }
    }
    return FALSE;
}

BOOL CPluginData::BuildMenu(HWND parent, BOOL force)
{
    CALL_STACK_MESSAGE3("CPluginData::BuildMenu() (%s v. %s)", DLLName, Version);
    if (GetLoaded() && SupportDynMenuExt && (!DynMenuWasAlreadyBuild || force))
    {
        DynMenuWasAlreadyBuild = TRUE; // prevent needless rebuilds of the menu, especially when building the menu for Last Command and again when opening a plugin submenu containing command in the Last Command
        if (PluginDynMenuIcons != NULL)
            TRACE_E("CPluginData::BuildMenu(): PluginDynMenuIcons is not NULL, please contact Petr Solin");
        ReleasePluginDynMenuIcons(); // drop it if it exists; it's unnecessary
        if (PluginIfaceForMenuExt.NotEmpty())
        {
            // instead of destroying it, we back up the old array
            TIndirectArray<CPluginMenuItem> oldMenuItems(max(1, MenuItems.Count), 1); // copy of the menu for hot key synchronization
            oldMenuItems.Add(MenuItems.GetData(), MenuItems.Count);                   // if the copy fails, IsGood() will return FALSE
            if (oldMenuItems.IsGood())
                MenuItems.DetachMembers(); // destroy them only after synchronization
            else
                MenuItems.DestroyMembers(); // remove all menu items; only the new ones apply

            CSalamanderBuildMenu salBuildMenu(Plugins.GetIndexJustForConnect(this));
            {
                CALL_STACK_MESSAGE3("PluginIfaceForMenuExt.BuildMenu(,) (%s v. %s)", DLLName, Version);
                PluginIfaceForMenuExt.BuildMenu(parent, &salBuildMenu); // call the plugin's BuildMenu
                HotKeysMerge(&oldMenuItems);                            // synchronize hot keys
                HotKeysEnsureIntegrity();                               // prevent conflicts with Salamander or another plugin
            }
            if (oldMenuItems.IsGood())
                oldMenuItems.DestroyMembers(); // we can now discard the old array
        }
        else
            TRACE_E("Plugin has dynamic menu so it must have menu extension interface (see CPluginInterfaceAbstract::GetInterfaceForMenuExt).");
    }
    return GetLoaded() && (!SupportDynMenuExt || PluginIfaceForMenuExt.NotEmpty());
}

BOOL CPluginData::ListArchive(CFilesWindow* panel, const char* archiveFileName, CSalamanderDirectory& dir,
                              CPluginDataInterfaceAbstract*& pluginData)
{
    CALL_STACK_MESSAGE4("CPluginData::ListArchive(, %s, ,) (%s v. %s)", archiveFileName, DLLName, Version);
    BOOL ret = FALSE;
    if (InitDLL(MainWindow->HWindow))
    {
        // Only this host panel listing can grant the bounded extension.
        // Old plugins and other SDK directory allocations keep their limits.
        if (panel && GetProcAddress(DLL, SalamanderSdk::UnicodeArchiveListingExportName) &&
            GetProcAddress(DLL, SalamanderSdk::UnicodeArchiveExtractionExportName))
            dir.ConfigureExtendedArchivePaths(archiveFileName);
        if (panel && GetProcAddress(DLL, SalamanderSdk::UnicodeArchiveExtractionExportName))
        {
            const DWORD error = TryListArchivePanelOrLegacy(archiveFileName, dir, pluginData);
            if (error == ERROR_SUCCESS)
                return TRUE; // helper accounts for the opened interface
            if (error != ERROR_PROC_NOT_FOUND && error != ERROR_REVISION_MISMATCH)
            {
                if (error != ERROR_CANCELLED)
                    SalMessageBox(MainWindow->HWindow, GetErrorText(error), LoadStr(IDS_ERRORTITLE),
                                  MB_OK | MB_ICONEXCLAMATION);
                return FALSE;
            }
        }
        CSalamanderForOperations sc(panel);
        ret = PluginIfaceForArchiver.ListArchive(&sc, archiveFileName, &dir, pluginData);
#ifdef _DEBUG
        if (ret && pluginData != NULL)
            OpenedPDCounter++; // increment OpenedPDCounter
#endif
    }
    return ret;
}

BOOL CPluginData::UnpackArchive(CFilesWindow* panel, const char* archiveFileName,
                                CPluginDataInterfaceAbstract* pluginData,
                                const char* targetDir, const char* archiveRoot,
                                SalEnumSelection nextName, void* param)
{
    CALL_STACK_MESSAGE6("CPluginData::UnpackArchive(, %s, , %s, %s, ,) (%s v. %s)", archiveFileName,
                        targetDir, archiveRoot, DLLName, Version);
    BOOL ret = FALSE;
    if (InitDLL(MainWindow->HWindow))
    {
        CSalamanderForOperations sc(panel);
        ret = PluginIfaceForArchiver.UnpackArchive(&sc, archiveFileName, pluginData, targetDir,
                                                   archiveRoot, nextName, param);
    }
    return ret;
}

BOOL CPluginData::UnpackOneFile(CFilesWindow* panel, const char* archiveFileName,
                                CPluginDataInterfaceAbstract* pluginData, const char* nameInArchive,
                                const CFileData* fileData, const char* targetDir,
                                const char* newFileName, BOOL* renamingNotSupported)
{
    CALL_STACK_MESSAGE7("CPluginData::UnpackOneFile(, %s, , %s, , %s, %s, ) (%s v. %s)", archiveFileName,
                        nameInArchive, targetDir, newFileName, DLLName, Version);
    BOOL ret = FALSE;
    if (InitDLL(MainWindow->HWindow))
    {
        CSalamanderForOperations sc(panel);
        CreateSafeWaitWindow(LoadStr(IDS_UNPACKINGFILEFROMARC), NULL, 2000, FALSE, MainWindow->HWindow);
        ret = PluginIfaceForArchiver.UnpackOneFile(&sc, archiveFileName, pluginData, nameInArchive,
                                                   fileData, targetDir, newFileName, renamingNotSupported);
        DestroySafeWaitWindow();
    }
    return ret;
}

BOOL CPluginData::PackToArchive(CFilesWindow* panel, const char* archiveFileName,
                                const char* archiveRoot, BOOL move, const char* sourceDir,
                                SalEnumSelection2 nextName, void* param)
{
    CALL_STACK_MESSAGE7("CPluginData::PackToArchive(, %s, %s, %d, %s, ,) (%s v. %s)", archiveFileName,
                        archiveRoot, move, sourceDir, DLLName, Version);
    BOOL ret = FALSE;
    if (InitDLL(MainWindow->HWindow))
    {
        CSalamanderForOperations sc(panel);
        ret = PluginIfaceForArchiver.PackToArchive(&sc, archiveFileName, archiveRoot, move, sourceDir, nextName, param);
    }
    return ret;
}

BOOL CPluginData::DeleteFromArchive(CFilesWindow* panel, const char* archiveFileName,
                                    CPluginDataInterfaceAbstract* pluginData, const char* archiveRoot,
                                    SalEnumSelection nextName, void* param)
{
    CALL_STACK_MESSAGE5("CPluginData::DeleteFromArchive(, %s, , %s, ,) (%s v. %s)",
                        archiveFileName, archiveRoot, DLLName, Version);
    BOOL ret = FALSE;
    if (InitDLL(MainWindow->HWindow))
    {
        CSalamanderForOperations sc(panel);
        ret = PluginIfaceForArchiver.DeleteFromArchive(&sc, archiveFileName, pluginData, archiveRoot, nextName, param);
    }
    return ret;
}

BOOL CPluginData::UnpackWholeArchive(CFilesWindow* panel, const char* archiveFileName, const char* mask,
                                     const char* targetDir, BOOL delArchiveWhenDone, CDynamicString* archiveVolumes)
{
    CALL_STACK_MESSAGE7("CPluginData::UnpackWholeArchive(, %s, %s, %s, %d,) (%s v. %s)", archiveFileName,
                        mask, targetDir, delArchiveWhenDone, DLLName, Version);
    BOOL ret = FALSE;
    if (InitDLL(MainWindow->HWindow))
    {
        CSalamanderForOperations sc(panel);
        ret = PluginIfaceForArchiver.UnpackWholeArchive(&sc, archiveFileName, mask, targetDir,
                                                        delArchiveWhenDone, archiveVolumes);
    }
    return ret;
}

BOOL CPluginData::CanCloseArchive(CFilesWindow* panel, const char* archiveFileName, BOOL force)
{
    CALL_STACK_MESSAGE5("CPluginData::CanCloseArchive(, %s, %d) (%s v. %s)", archiveFileName,
                        force, DLLName, Version);
    BOOL ret = TRUE;
    if (InitDLL(MainWindow->HWindow))
    {
        CSalamanderForOperations sc(panel);
        ret = PluginIfaceForArchiver.CanCloseArchive(&sc, archiveFileName, force,
                                                     (panel == MainWindow->LeftPanel) ? PANEL_LEFT : PANEL_RIGHT);
        if (force)
            ret = TRUE;
    }
    return ret;
}

BOOL CPluginData::CanViewFile(const char* name)
{
    CALL_STACK_MESSAGE4("CPluginData::CanViewFile(%s) (%s v. %s)", name, DLLName, Version);
    BOOL ret = FALSE;
    if (InitDLL(MainWindow->HWindow)
        /*&& PluginIfaceForViewer.NotEmpty()*/) // unnecessary, because downgrade is not possible and InitDLL checks the interfaces
    {
        ret = PluginIfaceForViewer.CanViewFile(name);
    }
    return ret;
}

BOOL WINAPI NavigatePluginViewerW(void* context, int sourceUID, int* index,
                                  const WCHAR* current, BOOL previous, BOOL onlySelected,
                                  WCHAR* result, DWORD capacity);
BOOL WINAPI TogglePluginViewerSelectionW(void* context, int sourceUID, int* index,
                                          const WCHAR* current);
BOOL WINAPI QueryPluginViewerSelectionW(void* context, int sourceUID, int* index,
                                        const WCHAR* current, BOOL* selected);

SalamanderSdk::UnicodeViewerProbeResult WINAPI ProbePluginViewerW(
    void* context, int sourceUID, int index, const WCHAR* current,
    BOOL previous, BOOL onlySelected);

// Keep V1 fallback policy at the two callers. The versioned services are
// stack-owned and may only be copied by the plugin during ViewFileW.
static bool TryViewWithNavigationW(SalamanderSdk::QueryUnicodeViewer query,
                                   CPluginInterfaceAbstract* plugin, const WCHAR* name,
                                   int left, int top, int width, int height, UINT showCmd,
                                   BOOL alwaysOnTop, BOOL returnLock, HANDLE* lock, BOOL* lockOwner,
                                   int sourceUID, int index, BOOL& viewed)
{
    SalamanderSdk::UnicodeViewerV2 extension{};
    if (SalamanderSdk::NegotiateUnicodeViewerV5(query, extension))
    {
        const SalamanderSdk::UnicodeViewerServicesV5 services{
            {{{static_cast<DWORD>(sizeof(SalamanderSdk::UnicodeViewerServicesV5)),
               plugin, NavigatePluginViewerW}, TogglePluginViewerSelectionW},
             QueryPluginViewerSelectionW}, ProbePluginViewerW};
        viewed = extension.ViewFileW(name, left, top, width, height, showCmd, alwaysOnTop,
            returnLock, lock, lockOwner, NULL, sourceUID, index, &services.V4.V3.V2);
        return true;
    }
    if (SalamanderSdk::NegotiateUnicodeViewerV4(query, extension))
    {
        const SalamanderSdk::UnicodeViewerServicesV4 services{
            {{static_cast<DWORD>(sizeof(SalamanderSdk::UnicodeViewerServicesV4)),
              plugin, NavigatePluginViewerW}, TogglePluginViewerSelectionW},
            QueryPluginViewerSelectionW};
        viewed = extension.ViewFileW(name, left, top, width, height, showCmd, alwaysOnTop,
            returnLock, lock, lockOwner, NULL, sourceUID, index, &services.V3.V2);
        return true;
    }
    if (SalamanderSdk::NegotiateUnicodeViewerV3(query, extension))
    {
        const SalamanderSdk::UnicodeViewerServicesV3 services{
            {static_cast<DWORD>(sizeof(SalamanderSdk::UnicodeViewerServicesV3)),
             plugin, NavigatePluginViewerW}, TogglePluginViewerSelectionW};
        viewed = extension.ViewFileW(name, left, top, width, height, showCmd, alwaysOnTop,
            returnLock, lock, lockOwner, NULL, sourceUID, index, &services.V2);
        return true;
    }
    if (SalamanderSdk::NegotiateUnicodeViewerV2(query, extension))
    {
        const SalamanderSdk::UnicodeViewerServicesV2 services{
            static_cast<DWORD>(sizeof(SalamanderSdk::UnicodeViewerServicesV2)),
            plugin, NavigatePluginViewerW};
        viewed = extension.ViewFileW(name, left, top, width, height, showCmd, alwaysOnTop,
            returnLock, lock, lockOwner, NULL, sourceUID, index, &services);
        return true;
    }
    return false;
}

BOOL CPluginData::ViewFile(const char* name, int left, int top, int width, int height,
                           UINT showCmd, BOOL alwaysOnTop, BOOL returnLock,
                           HANDLE* lock, BOOL* lockOwner, int enumFilesSourceUID,
                           int enumFilesCurrentIndex)
{
    CALL_STACK_MESSAGE13("CPluginData::ViewFile(%s, %d, %d, %d, %d, %u, %d, %d, , , %d, %d) (%s v. %s)",
                         name, left, top, width, height, showCmd, alwaysOnTop, returnLock,
                         enumFilesSourceUID, enumFilesCurrentIndex, DLLName, Version);
    BOOL ret = FALSE;
    if (InitDLL(MainWindow->HWindow)
        /*&& PluginIfaceForViewer.NotEmpty()*/) // unnecessary, because downgrade is impossible and InitDLL checks the interfaces
    {
        // A regular disk/Find source can use the same W navigation as a
        // Unicode-only file. Keep V1/SDK103-only plugins and cache opens on
        // their original path. Never retry a V2 callback that has run.
        if (!returnLock && name && *name && enumFilesSourceUID >= 0 &&
            enumFilesCurrentIndex >= 0)
        {
            const auto query = reinterpret_cast<SalamanderSdk::QueryUnicodeViewer>(
                GetProcAddress(DLL, SalamanderSdk::UnicodeViewerExportName));
            if (query)
            {
                std::wstring extended;
                try
                {
                    DWORD error = ERROR_SUCCESS;
                    if (Salamander::TryMakeExtendedLengthPathFromAnsi(name, extended, error))
                    {
                        // The legacy dispatcher may have used a DOS short
                        // name. Recover the actual long spelling before
                        // handing its identity to the W enumerator.
                        std::wstring exact(32768, L'\0');
                        const DWORD length = GetLongPathNameW(extended.c_str(), exact.data(),
                                                               static_cast<DWORD>(exact.size()));
                        if (length && length < exact.size())
                        {
                            exact.resize(length);
                            extended.swap(exact);
                        }
                        else
                            extended.clear();
                    }
                }
                catch (...)
                {
                    extended.clear();
                }
                if (!extended.empty())
                {
                    EnterPlugin();
                    struct PluginCallScope
                    {
                        ~PluginCallScope() { LeavePlugin(); }
                    } scope;
                    try
                    {
                        if (TryViewWithNavigationW(query, PluginIface.GetInterface(), extended.c_str(),
                                left, top, width, height, showCmd, alwaysOnTop, returnLock, lock, lockOwner,
                                enumFilesSourceUID, enumFilesCurrentIndex, ret))
                            return ret;
                    }
                    catch (...)
                    {
                        return FALSE;
                    }
                }
            }
        }
        ret = PluginIfaceForViewer.ViewFile(name, left, top, width, height, showCmd, alwaysOnTop,
                                            returnLock, lock, lockOwner, NULL, enumFilesSourceUID,
                                            enumFilesCurrentIndex);
        if (ret && returnLock && *lock != NULL && *lockOwner)
        { // add the 'lock' handle to HANDLES (the disk cache will want to close it; it will look for it there)
            HANDLES_ADD(__htEvent, __hoCreateEvent, *lock);
        }
    }
    return ret;
}

// The new W entry points are deliberately separate from the SDK-103
// dispatch. A nonzero status describes dispatch/negotiation failure, not
// a negative CanViewFileW result. Do not retry a failed W operation via ANSI.
// Optional W archive listing. Keep the module initialized and refresh
// suppression active throughout negotiation and collection; never retain a
// callback pointer beyond this call or fall back on a failed enumeration.
DWORD CPluginData::TryListArchiveMembersW(const WCHAR* archivePath, Salamander::UnicodeArchiveSnapshot& snapshot)
{
    snapshot.Clear();
    if (!archivePath || !*archivePath)
        return ERROR_INVALID_PARAMETER;
    if (!InitDLL(MainWindow->HWindow))
        return ERROR_DLL_INIT_FAILED;
    if (!PluginIfaceForArchiver.NotEmpty())
        return ERROR_NOT_SUPPORTED;

    const auto query = reinterpret_cast<SalamanderSdk::QueryUnicodeArchiveListing>(
        GetProcAddress(DLL, SalamanderSdk::UnicodeArchiveListingExportName));
    if (!query)
        return ERROR_PROC_NOT_FOUND;

    DWORD result = ERROR_REVISION_MISMATCH;
    EnterPlugin();
    try
    {
        SalamanderSdk::UnicodeArchiveListingV1 extension{};
        if (SalamanderSdk::NegotiateUnicodeArchiveListingV1(query, extension))
            result = snapshot.Load(archivePath, extension);
    }
    catch (const std::bad_alloc&)
    {
        result = ERROR_NOT_ENOUGH_MEMORY;
    }
    catch (...)
    {
        result = ERROR_INVALID_DATA;
    }
    LeavePlugin();
    if (result != ERROR_SUCCESS)
        snapshot.Clear();
    return result;
}

namespace
{
struct CUnicodePanelListingCollector
{
    SalamanderSdk::UnicodeArchiveMemberSinkV1 Sink;
    void* Context;
    std::vector<CFileData>& Metadata;
    DWORD Error = ERROR_SUCCESS;

    static BOOL WINAPI Collect(void* opaque, const SalamanderSdk::UnicodeArchiveMemberV1* member,
                                const CFileData* row)
    {
        auto* self = static_cast<CUnicodePanelListingCollector*>(opaque);
        if (!self || self->Error != ERROR_SUCCESS)
            return FALSE;
        if (!member || member->Size != sizeof(*member) ||
            member->Index != self->Metadata.size() || !row ||
            row->Name || row->Ext || row->DosName || row->NameLen ||
            !row->PluginData ||
            row->Size.Value != (member->IsDirectory ? 0 : member->UnpackedSize) ||
            (!!(row->Attr & FILE_ATTRIBUTE_DIRECTORY) != !!member->IsDirectory))
        {
            self->Error = ERROR_INVALID_DATA;
            return FALSE;
        }
        try
        {
            if (!self->Sink(self->Context, member))
                return FALSE;
            // The plugin interface owns the opaque native data. This copy
            // never frees it and is discarded if enumeration fails.
            self->Metadata.push_back(*row);
            return TRUE;
        }
        catch (const std::bad_alloc&)
        {
            self->Error = ERROR_NOT_ENOUGH_MEMORY;
        }
        catch (...)
        {
            self->Error = ERROR_INVALID_DATA;
        }
        return FALSE;
    }
};
} // namespace

DWORD CPluginData::TryListArchivePanelOrLegacy(const char* archivePath, CSalamanderDirectory& dir,
                                               CPluginDataInterfaceAbstract*& pluginData)
{
    pluginData = NULL;
    const auto query = reinterpret_cast<SalamanderSdk::QueryUnicodeArchivePanelListingV2>(
        GetProcAddress(DLL, SalamanderSdk::UnicodeArchivePanelListingExportName));
    if (!query)
        return ERROR_PROC_NOT_FOUND;

    CPluginDataInterfaceAbstract* candidateInterface = NULL;
    std::vector<CFileData> candidateMetadata;
    Salamander::UnicodeArchiveSnapshot snapshot;
    BOOL useWide = FALSE;
    DWORD result = ERROR_REVISION_MISMATCH;
    DWORD collectionError = ERROR_SUCCESS;
    EnterPlugin();
    try
    {
        SalamanderSdk::UnicodeArchivePanelListingV3 selection{};
        const bool canSelect = SalamanderSdk::NegotiateUnicodeArchivePanelListingV3(query, selection);
        SalamanderSdk::UnicodeArchivePanelListingV2 extension{};
        if (canSelect || SalamanderSdk::NegotiateUnicodeArchivePanelListingV2(query, extension))
        {
            std::wstring nativePath;
            if (!Salamander::TryGetUnicodePanelDirectory(archivePath, nativePath))
                result = ERROR_NO_UNICODE_TRANSLATION;
            else
            {
                result = snapshot.LoadWithEnumerator(nativePath.c_str(),
                    [&](const WCHAR*, SalamanderSdk::UnicodeArchiveMemberSinkV1 sink, void* context)
                    {
                        CUnicodePanelListingCollector collector{sink, context, candidateMetadata};
                        const BOOL complete = canSelect
                            ? selection.ListPanelIfRequiredW(nativePath.c_str(), CUnicodePanelListingCollector::Collect,
                                &collector, &useWide, &candidateInterface)
                            : extension.ListPanelOrLegacy(archivePath, &dir,
                                CUnicodePanelListingCollector::Collect, &collector, &useWide, &candidateInterface);
                        collectionError = collector.Error;
                        return complete;
                    });
                // Only negotiation failure permits legacy fallback. A failed
                // actual enumeration must not silently open the archive again.
                if (result == ERROR_PROC_NOT_FOUND || result == ERROR_REVISION_MISMATCH)
                    result = ERROR_INVALID_DATA;
                if (collectionError != ERROR_SUCCESS)
                    result = collectionError;
                if (result == ERROR_SUCCESS)
                {
                    // Only an explicit successful V3 decline with no
                    // provisional output authorizes the legacy listing.
                    if (canSelect && !useWide && !candidateInterface && candidateMetadata.empty() &&
                        snapshot.Members().empty() && !dir.GetFilesCount() && !dir.GetDirsCount())
                        result = ERROR_REVISION_MISMATCH;
                    else if (!candidateInterface || (canSelect && !useWide) ||
                        candidateMetadata.size() != snapshot.Members().size() ||
                        (useWide && (dir.GetFilesCount() || dir.GetDirsCount())) ||
                        (!useWide && !candidateMetadata.empty()))
                        result = ERROR_INVALID_DATA;
                    else if (useWide)
                    {
                        CPluginDataInterfaceEncapsulation iface(candidateInterface, DLLName, Version,
                                                                 PluginIface.GetInterface(), BuiltForVersion);
                        if (iface.CallReleaseForFiles() || iface.CallReleaseForDirs())
                            result = ERROR_INVALID_DATA;
                        else
                        {
                            std::unique_ptr<CUnicodeArchivePanelTree> tree(new CUnicodeArchivePanelTree);
                            result = tree ? tree->Build(snapshot, candidateMetadata, ::Configuration.SortDirsByExt)
                                          : ERROR_NOT_ENOUGH_MEMORY;
                            if (result == ERROR_SUCCESS)
                                result = dir.AdoptWidePanelTree(tree);
                        }
                    }
                }
            }
        }
    }
    catch (const std::bad_alloc&)
    {
        result = ERROR_NOT_ENOUGH_MEMORY;
    }
    catch (...)
    {
        result = ERROR_INVALID_DATA;
    }
    LeavePlugin();

#ifdef _DEBUG
    if (candidateInterface)
        OpenedPDCounter++;
#endif
    if (result != ERROR_SUCCESS)
    {
        dir.Clear(candidateInterface);
        if (candidateInterface)
            PluginIface.ReleasePluginDataInterface(candidateInterface);
        return result;
    }
    pluginData = candidateInterface;
    return ERROR_SUCCESS;
}

DWORD CPluginData::TryListArchivePanelW(const WCHAR* archivePath,
                                        Salamander::UnicodeArchiveSnapshot& snapshot,
                                        std::vector<CFileData>& metadata,
                                        CPluginDataInterfaceAbstract*& pluginData)
{
    // Do not discard a caller's live interface or borrowed row metadata.
    if (pluginData || !metadata.empty())
        return ERROR_INVALID_PARAMETER;
    snapshot.Clear();
    if (!archivePath || !*archivePath)
        return ERROR_INVALID_PARAMETER;
    if (!InitDLL(MainWindow->HWindow))
        return ERROR_DLL_INIT_FAILED;
    if (!PluginIfaceForArchiver.NotEmpty())
        return ERROR_NOT_SUPPORTED;

    const auto query = reinterpret_cast<SalamanderSdk::QueryUnicodeArchivePanelListing>(
        GetProcAddress(DLL, SalamanderSdk::UnicodeArchivePanelListingExportName));
    if (!query)
        return ERROR_PROC_NOT_FOUND;

    CPluginDataInterfaceAbstract* candidateInterface = NULL;
    std::vector<CFileData> candidateMetadata;
    DWORD result = ERROR_REVISION_MISMATCH;
    DWORD collectionError = ERROR_SUCCESS;
    EnterPlugin();
    try
    {
        SalamanderSdk::UnicodeArchivePanelListingV1 extension{};
        if (SalamanderSdk::NegotiateUnicodeArchivePanelListingV1(query, extension))
        {
            result = snapshot.LoadWithEnumerator(archivePath,
                [&](const WCHAR* path, SalamanderSdk::UnicodeArchiveMemberSinkV1 sink, void* context)
                {
                    CUnicodePanelListingCollector collector{sink, context, candidateMetadata};
                    const BOOL complete = extension.ListPanelW(path, CUnicodePanelListingCollector::Collect,
                                                                 &collector, &candidateInterface);
                    collectionError = collector.Error;
                    return complete;
                });
            if (collectionError != ERROR_SUCCESS)
                result = collectionError;
            if (result == ERROR_SUCCESS)
            {
                if (!candidateInterface || candidateMetadata.size() != snapshot.Members().size())
                    result = ERROR_INVALID_DATA;
                else
                {
                    CPluginDataInterfaceEncapsulation iface(candidateInterface, DLLName, Version,
                                                             PluginIface.GetInterface(), BuiltForVersion);
                    if (iface.CallReleaseForFiles() || iface.CallReleaseForDirs())
                        result = ERROR_INVALID_DATA;
                }
            }
        }
    }
    catch (const std::bad_alloc&)
    {
        result = ERROR_NOT_ENOUGH_MEMORY;
    }
    catch (...)
    {
        result = ERROR_INVALID_DATA;
    }
    LeavePlugin();

#ifdef _DEBUG
    if (candidateInterface)
        OpenedPDCounter++;
#endif
    if (result != ERROR_SUCCESS)
    {
        snapshot.Clear();
        candidateMetadata.clear();
        if (candidateInterface)
            PluginIface.ReleasePluginDataInterface(candidateInterface);
        return result;
    }

    metadata.swap(candidateMetadata);
    pluginData = candidateInterface;
    return ERROR_SUCCESS;
}

DWORD CPluginData::TryPrepareArchivePanelW(const WCHAR* archivePath, BOOL sortDirsByExt,
                                           std::unique_ptr<CUnicodeArchivePanelTree>& tree,
                                           CPluginDataInterfaceAbstract*& pluginData)
{
    if (tree || pluginData)
        return ERROR_INVALID_PARAMETER;

    std::unique_ptr<CUnicodeArchivePanelTree> candidate;
    CPluginDataInterfaceAbstract* candidateInterface = NULL;
    DWORD error = ERROR_SUCCESS;
    try
    {
        candidate.reset(new CUnicodeArchivePanelTree);
        if (!candidate)
            return ERROR_NOT_ENOUGH_MEMORY;
        Salamander::UnicodeArchiveSnapshot snapshot;
        std::vector<CFileData> metadata;
        error = TryListArchivePanelW(archivePath, snapshot, metadata, candidateInterface);
        if (error == ERROR_SUCCESS)
            error = candidate->Build(snapshot, metadata, sortDirsByExt);
    }
    catch (const std::bad_alloc&)
    {
        error = ERROR_NOT_ENOUGH_MEMORY;
    }
    catch (...)
    {
        error = ERROR_INVALID_DATA;
    }

    if (error != ERROR_SUCCESS)
    {
        candidate.reset();
        if (candidateInterface)
            PluginIface.ReleasePluginDataInterface(candidateInterface);
        return error;
    }
    tree.swap(candidate);
    pluginData = candidateInterface;
    return ERROR_SUCCESS;
}

DWORD CPluginData::TryExtractArchivePanelRowsW(CSalamanderForOperationsAbstract* operations,
                                               const CUnicodeArchivePanelTree& tree,
                                               std::size_t directory,
                                               const CFileData* const* rows, const BOOL* isDir,
                                               std::size_t count, const WCHAR* targetDirectory,
                                               DWORD& publishedCount, DWORD& cleanupError,
                                               DWORD& skippedCount, const char*& failureDetail)
{
    publishedCount = 0;
    cleanupError = ERROR_SUCCESS;
    skippedCount = 0;
    failureDetail = nullptr;
    const auto* snapshot = tree.GetSnapshot();
    if (!snapshot)
        return ERROR_INVALID_STATE;
    std::vector<Salamander::UnicodeArchivePanelRow> selected;
    const DWORD error = tree.CollectSelection(directory, rows, isDir, count, selected);
    if (error != ERROR_SUCCESS)
        return error;
    return TryExtractArchiveSelectionW(operations, *snapshot, directory, selected,
                                      targetDirectory, publishedCount, cleanupError, skippedCount, failureDetail);
}

DWORD CPluginData::TryCreateArchiveW(CFilesWindow* panel, const WCHAR* archivePath,
    HANDLE source, const WCHAR* memberName)
{
    if (!panel || !archivePath || !*archivePath || source == INVALID_HANDLE_VALUE ||
        !memberName || !*memberName || !SupportCustomPack)
        return ERROR_INVALID_PARAMETER;
    if (!InitDLL(MainWindow->HWindow))
        return ERROR_DLL_INIT_FAILED;
    if (!PluginIfaceForArchiver.NotEmpty())
        return ERROR_NOT_SUPPORTED;

    DWORD error = ERROR_REVISION_MISMATCH;
    EnterPlugin();
    try
    {
        const auto query = reinterpret_cast<SalamanderSdk::QueryUnicodeArchiveCreation>(
            GetProcAddress(DLL, SalamanderSdk::UnicodeArchiveCreationExportName));
        SalamanderSdk::UnicodeArchiveCreationV1 extension{};
        if (!query)
            error = ERROR_NOT_SUPPORTED;
        else if (SalamanderSdk::NegotiateUnicodeArchiveCreationV1(query, extension))
        {
            CSalamanderForOperations operations(panel);
            SetLastError(ERROR_SUCCESS);
            if (extension.CreateArchiveW(&operations, archivePath, source, memberName))
                error = ERROR_SUCCESS;
            else
            {
                error = GetLastError();
                if (error == ERROR_SUCCESS)
                    error = ERROR_GEN_FAILURE;
            }
        }
    }
    catch (const std::bad_alloc&) { error = ERROR_NOT_ENOUGH_MEMORY; }
    catch (...) { error = ERROR_INVALID_DATA; }
    LeavePlugin();
    return error;
}

bool CPluginData::SupportsUnicodeArchiveUpdateW()
{
    return SupportCustomPack && InitDLL(MainWindow->HWindow) && PluginIfaceForArchiver.NotEmpty() &&
        GetProcAddress(DLL, SalamanderSdk::UnicodeArchiveUpdateExportName) != nullptr;
}

DWORD CPluginData::TryUpdateArchiveW(CFilesWindow* panel, const WCHAR* archivePath, HANDLE source,
    const WCHAR* memberName, const BY_HANDLE_FILE_INFORMATION& expectedArchive, BOOL overwriteArchive)
{
    if (!panel || !archivePath || !*archivePath || source == INVALID_HANDLE_VALUE || !memberName || !*memberName)
        return ERROR_INVALID_PARAMETER;
    if (!SupportsUnicodeArchiveUpdateW())
        return ERROR_NOT_SUPPORTED;

    DWORD error = ERROR_REVISION_MISMATCH;
    EnterPlugin();
    try
    {
        const auto query = reinterpret_cast<SalamanderSdk::QueryUnicodeArchiveUpdate>(
            GetProcAddress(DLL, SalamanderSdk::UnicodeArchiveUpdateExportName));
        SalamanderSdk::UnicodeArchiveUpdateV1 extension{};
        if (SalamanderSdk::NegotiateUnicodeArchiveUpdateV1(query, extension))
        {
            CSalamanderForOperations operations(panel);
            SetLastError(ERROR_SUCCESS);
            if (extension.UpdateArchiveW(&operations, archivePath, source, memberName, &expectedArchive, overwriteArchive))
                error = ERROR_SUCCESS;
            else
            {
                error = GetLastError();
                if (error == ERROR_SUCCESS)
                    error = ERROR_GEN_FAILURE;
            }
        }
    }
    catch (const std::bad_alloc&) { error = ERROR_NOT_ENOUGH_MEMORY; }
    catch (...) { error = ERROR_INVALID_DATA; }
    LeavePlugin();
    return error;
}

bool CPluginData::SupportsUnicodeArchiveDeletionW() const
{
    return SupportPanelEdit && DLL &&
        GetProcAddress(DLL, SalamanderSdk::UnicodeArchiveDeletionExportName) != nullptr;
}

DWORD CPluginData::TryDeleteArchivePanelRowsW(CSalamanderForOperationsAbstract* operations,
    const CUnicodeArchivePanelTree& tree, std::size_t directory,
    CPluginDataInterfaceAbstract* panelData, const CFileData* const* rows,
    const BOOL* isDir, std::size_t count)
{
    if (!operations || !operations->ProgressGetHWND() || !panelData ||
        !rows || !isDir || !count || !SupportsUnicodeArchiveDeletionW())
        return ERROR_NOT_SUPPORTED;
    const auto* snapshot = tree.GetSnapshot();
    if (!snapshot)
        return ERROR_INVALID_STATE;
    DWORD error = ERROR_INVALID_DATA;
    EnterPlugin();
    try
    {
        const auto query = reinterpret_cast<SalamanderSdk::QueryUnicodeArchiveDeletion>(
            GetProcAddress(DLL, SalamanderSdk::UnicodeArchiveDeletionExportName));
        SalamanderSdk::UnicodeArchiveDeletionV1 extension{};
        if (!SalamanderSdk::NegotiateUnicodeArchiveDeletionV1(query, extension))
            error = ERROR_REVISION_MISMATCH;
        else
        {
            std::vector<Salamander::UnicodeArchivePanelRow> selected;
            error = tree.CollectSelection(directory, rows, isDir, count, selected);
            if (error == ERROR_SUCCESS)
            {
                const auto& members = snapshot->Members();
                if (members.empty() || members.size() > MAXDWORD || selected.empty() ||
                    selected.size() > MAXDWORD)
                    error = ERROR_INVALID_DATA;
                else
                {
                    std::vector<DWORD> indices;
                    indices.reserve(selected.size());
                    for (const auto& row : selected)
                    {
                        if (row.Kind != Salamander::UnicodeArchiveRowKind::File ||
                            row.Index >= members.size())
                        {
                            error = ERROR_NOT_SUPPORTED;
                            break;
                        }
                        indices.push_back(members[row.Index].Metadata.Index);
                    }
                    if (error == ERROR_SUCCESS)
                    {
                        std::vector<SalamanderSdk::UnicodeArchiveMemberV1> expected;
                        expected.reserve(members.size());
                        for (const auto& member : members)
                        {
                            auto metadata = member.Metadata;
                            metadata.Path = member.Path.c_str();
                            expected.push_back(metadata);
                        }
                        SetLastError(ERROR_SUCCESS);
                        if (!extension.DeleteMembersW(operations, snapshot->ArchivePath().c_str(), panelData,
                            expected.data(), static_cast<DWORD>(expected.size()),
                            indices.data(), static_cast<DWORD>(indices.size())))
                        {
                            error = GetLastError();
                            if (error == ERROR_SUCCESS)
                                error = ERROR_GEN_FAILURE;
                        }
                    }
                }
            }
        }
    }
    catch (const std::bad_alloc&) { error = ERROR_NOT_ENOUGH_MEMORY; }
    catch (...) { error = ERROR_INVALID_DATA; }
    LeavePlugin();
    return error;
}

namespace
{
// The sink writes ONLY through the caller's already-owned staging handles.
// In particular, decoder callbacks never resolve a name, reopen a path,
// prompt the user, publish a destination, or close a borrowed handle.
class CUnicodeArchiveStagingSink
{
    struct Entry
    {
        HANDLE File;
        ULONGLONG Size;
        ULONGLONG Written = 0;
        bool Complete = false;
    };
    std::map<DWORD, Entry> Entries;
    DWORD Error = ERROR_SUCCESS;
    SRWLOCK Lock = SRWLOCK_INIT;

    struct Guard
    {
        SRWLOCK* Lock;
        explicit Guard(SRWLOCK* lock) : Lock(lock) { AcquireSRWLockExclusive(Lock); }
        ~Guard() { ReleaseSRWLockExclusive(Lock); }
    };

    HRESULT Fail(DWORD error)
    {
        if (Error == ERROR_SUCCESS)
            Error = error ? error : ERROR_GEN_FAILURE;
        return HRESULT_FROM_WIN32(Error);
    }

    static HRESULT WINAPI Write(void* context, DWORD index, const void* data, DWORD size)
    {
        if (!context)
            return E_INVALIDARG;
        auto& self = *static_cast<CUnicodeArchiveStagingSink*>(context);
        Guard guard(&self.Lock);
        if (self.Error != ERROR_SUCCESS)
            return HRESULT_FROM_WIN32(self.Error);
        const auto found = self.Entries.find(index);
        if (found == self.Entries.end() || found->second.Complete ||
            (size != 0 && !data))
            return self.Fail(ERROR_INVALID_DATA);
        auto& entry = found->second;
        if (entry.Written > entry.Size || size > entry.Size - entry.Written)
            return self.Fail(ERROR_INVALID_DATA);

        const BYTE* bytes = static_cast<const BYTE*>(data);
        DWORD remaining = size;
        while (remaining)
        {
            DWORD written = 0;
            const DWORD chunk = remaining > 4u * 1024u * 1024u ? 4u * 1024u * 1024u : remaining;
            if (!WriteFile(entry.File, bytes, chunk, &written, NULL))
                return self.Fail(GetLastError());
            if (!written || written > chunk)
                return self.Fail(ERROR_WRITE_FAULT);
            entry.Written += written;
            bytes += written;
            remaining -= written;
        }
        return S_OK;
    }

    static HRESULT WINAPI Complete(void* context, DWORD index)
    {
        if (!context)
            return E_INVALIDARG;
        auto& self = *static_cast<CUnicodeArchiveStagingSink*>(context);
        Guard guard(&self.Lock);
        if (self.Error != ERROR_SUCCESS)
            return HRESULT_FROM_WIN32(self.Error);
        const auto found = self.Entries.find(index);
        if (found == self.Entries.end() || found->second.Complete ||
            found->second.Written != found->second.Size)
            return self.Fail(ERROR_INVALID_DATA);

        auto& entry = found->second;
        LARGE_INTEGER size{};
        if (!GetFileSizeEx(entry.File, &size))
            return self.Fail(GetLastError());
        if (size.QuadPart < 0 || static_cast<ULONGLONG>(size.QuadPart) != entry.Size)
            return self.Fail(ERROR_INVALID_DATA);
        if (!FlushFileBuffers(entry.File))
            return self.Fail(GetLastError());
        entry.Complete = true;
        return S_OK;
    }

public:
    DWORD Initialize(const SalamanderSdk::UnicodeArchiveMemberV1* expected,
                     const HANDLE* files, DWORD count)
    {
        if (!expected || !files || !count || count > INT_MAX)
            return ERROR_INVALID_PARAMETER;

        // Detect distinct handles referring to the same file, not just
        // repeated handle values. No decoder callbacks before all checks.
        std::map<std::tuple<DWORD, DWORD, DWORD>, bool> identities;
        for (DWORD i = 0; i < count; ++i)
        {
            const auto& member = expected[i];
            const HANDLE file = files[i];
            if (member.Size != sizeof(member) || !member.Path || !*member.Path ||
                member.IsDirectory || member.IsAnti ||
                !file || file == INVALID_HANDLE_VALUE)
                return ERROR_INVALID_PARAMETER;
            if (GetFileType(file) != FILE_TYPE_DISK)
                return ERROR_INVALID_HANDLE;

            BY_HANDLE_FILE_INFORMATION info{};
            if (!GetFileInformationByHandle(file, &info))
                return GetLastError();
            if ((info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
                info.nNumberOfLinks != 1 || (!info.nFileIndexHigh && !info.nFileIndexLow) ||
                info.nFileSizeHigh || info.nFileSizeLow)
                return ERROR_INVALID_DATA;

            LARGE_INTEGER zero{}, position{};
            if (!SetFilePointerEx(file, zero, &position, FILE_CURRENT))
                return GetLastError();
            if (position.QuadPart != 0)
                return ERROR_INVALID_DATA;

            if (!identities.emplace(std::make_tuple(info.dwVolumeSerialNumber,
                                                    info.nFileIndexHigh, info.nFileIndexLow), true).second ||
                !Entries.emplace(member.Index, Entry{file, member.UnpackedSize}).second)
                return ERROR_INVALID_DATA;
        }
        return ERROR_SUCCESS;
    }

    SalamanderSdk::UnicodeArchiveOutputV1 Callbacks()
    {
        return {static_cast<DWORD>(sizeof(SalamanderSdk::UnicodeArchiveOutputV1)),
                this, Write, Complete};
    }

    DWORD Result(bool decoderSucceeded, DWORD diagnostic)
    {
        Guard guard(&Lock);
        if (Error != ERROR_SUCCESS)
            return Error;
        if (!decoderSucceeded)
            return diagnostic ? diagnostic : ERROR_GEN_FAILURE;
        for (const auto& member : Entries)
            if (!member.second.Complete)
                return ERROR_INVALID_DATA;
        return ERROR_SUCCESS;
    }
};
} // namespace

DWORD CPluginData::TryExtractArchiveFilesW(CSalamanderForOperationsAbstract* operations,
                                           const WCHAR* archivePath,
                                           const SalamanderSdk::UnicodeArchiveMemberV1* expected,
                                           const HANDLE* stagingFiles, DWORD count)
{
    if (!operations || !operations->ProgressGetHWND() || !archivePath || !*archivePath)
        return ERROR_INVALID_PARAMETER;
    if (!InitDLL(MainWindow->HWindow))
        return ERROR_DLL_INIT_FAILED;
    if (!PluginIfaceForArchiver.NotEmpty())
        return ERROR_NOT_SUPPORTED;

    const auto query = reinterpret_cast<SalamanderSdk::QueryUnicodeArchiveExtraction>(
        GetProcAddress(DLL, SalamanderSdk::UnicodeArchiveExtractionExportName));
    if (!query)
        return ERROR_PROC_NOT_FOUND;

    DWORD result = ERROR_REVISION_MISMATCH;
    EnterPlugin();
    try
    {
        SalamanderSdk::UnicodeArchiveExtractionV1 extension{};
        if (SalamanderSdk::NegotiateUnicodeArchiveExtractionV1(query, extension))
        {
            CUnicodeArchiveStagingSink sink;
            result = sink.Initialize(expected, stagingFiles, count);
            if (result == ERROR_SUCCESS)
            {
                const auto output = sink.Callbacks();
                SetLastError(ERROR_SUCCESS);
                const BOOL decoded = extension.ExtractFilesW(operations, archivePath, expected, count, &output);
                const DWORD diagnostic = GetLastError();
                result = sink.Result(decoded != FALSE, diagnostic);
            }
        }
    }
    catch (const std::bad_alloc&)
    {
        result = ERROR_NOT_ENOUGH_MEMORY;
    }
    catch (...)
    {
        result = ERROR_INVALID_DATA;
    }
    LeavePlugin();
    return result;
}

namespace
{
// Keep every existing parent directory open without delete sharing
// while creating and publishing staging files. Reject reparse points on open.
// Allow write sharing: a Win32 rename can open the destination directory
// internally with FILE_ADD_FILE (FILE_WRITE_DATA). Denying that access here
// can cause ERROR_SHARING_VIOLATION against our own directory handle.
// This is an ordinary Win32 path-based operation, not a handle-relative
// filesystem sandbox; in-place metadata changes and external drive/share
// mappings are outside its guarantees.
class CUnicodeArchiveStagingBatch
{
    struct OrdinalNameLess
    {
        bool operator()(const std::wstring& a, const std::wstring& b) const
        {
            const int result = CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE);
            if (!result)
                throw ERROR_INVALID_DATA;
            return result == CSTR_LESS_THAN;
        }
    };
    struct File
    {
        std::wstring Target;
        std::wstring RecoveryPath;
        std::wstring StagingPath;
        std::wstring RecoveryRecordPath;
        std::wstring RecoveryMessage;
        Salamander::ArchiveReplacementRecovery Recovery;
        std::vector<BYTE> StagingRename, DestinationRename, RecoveryRename;
        HANDLE Handle = INVALID_HANDLE_VALUE;
        HANDLE Original = INVALID_HANDLE_VALUE;
        HANDLE RecoveryRecord = INVALID_HANDLE_VALUE;
        BY_HANDLE_FILE_INFORMATION OriginalInfo{};
        HWND DialogParent = nullptr;
        bool Published = false;
        bool Skipped = false;
    };

    struct Directory
    {
        HANDLE* Handle;
        const SalamanderSdk::UnicodeArchiveMemberV1* Metadata;
    };

    std::vector<File> Files;
    std::map<std::wstring, HANDLE> Parents;
    std::map<std::wstring, bool, OrdinalNameLess> TargetNames;
    std::vector<Directory> Directories;
    bool KeepDirectories = false;
    DWORD RollbackError = ERROR_SUCCESS;
    HANDLE ArchiveReadLock = INVALID_HANDLE_VALUE;
    enum class OverwritePolicy { Ask, ReplaceAll, SkipAll };
    OverwritePolicy Policy = OverwritePolicy::Ask;
    // Static diagnostic labels, never borrowed paths or mutable buffers.
    const char* FailureDetail = nullptr;

    // Match the existing localized overwrite dialog metadata format. Only
    // path controls need the UTF-16 extension, never an ANSI path lookup.
    static void OverwriteInfo(char (&buffer)[500], ULONGLONG size,
                              const FILETIME* lastWrite, DWORD attrs)
    {
        char number[50], date[50]{}, time[50]{}, attr[30]{};
        NumberToStr(number, CQuadWord(static_cast<DWORD>(size), static_cast<DWORD>(size >> 32)));
        FILETIME local{};
        SYSTEMTIME st{};
        if (lastWrite && FileTimeToLocalFileTime(lastWrite, &local) &&
            FileTimeToSystemTime(&local, &st))
        {
            if (!GetDateFormatA(LOCALE_USER_DEFAULT, DATE_SHORTDATE, &st, nullptr, date, 50))
                sprintf_s(date, "%u.%u.%u", st.wDay, st.wMonth, st.wYear);
            if (!GetTimeFormatA(LOCALE_USER_DEFAULT, 0, &st, nullptr, time, 50))
                sprintf_s(time, "%u:%02u:%02u", st.wHour, st.wMinute, st.wSecond);
        }
        GetAttrsString(attr, attrs);
        _snprintf_s(buffer, _TRUNCATE, "%s, %s, %s%s%s", number, date, time,
                    attr[0] ? ", " : "", attr);
    }

    DWORD CheckOrdinaryTarget(HANDLE handle, BY_HANDLE_FILE_INFORMATION& info)
    {
        FailureDetail = "Overwrite: GetFileInformationByHandle (target)";
        if (!GetFileInformationByHandle(handle, &info))
            return GetLastError();
        FailureDetail = "Overwrite: target is not an ordinary identifiable file";
        if (!Salamander::UnicodeFileOperationsDetail::HasRegularFileIdentity(info))
            return ERROR_NOT_SUPPORTED;
        FailureDetail = "Overwrite: target hardlink count is not one";
        if (info.nNumberOfLinks != 1)
            return ERROR_NOT_SUPPORTED;
        FailureDetail = "Overwrite: target attributes are outside NORMAL/ARCHIVE";
        if (info.dwFileAttributes & ~(FILE_ATTRIBUTE_NORMAL | FILE_ATTRIBUTE_ARCHIVE))
            return ERROR_NOT_SUPPORTED;
        Salamander::UnicodeFileOperationsDetail::MoveStreams streams;
        DWORD error = ERROR_SUCCESS;
        FailureDetail = "Overwrite: FileStreamInfo query or validation failed";
        if (!Salamander::UnicodeFileOperationsDetail::ReadMoveStreams(handle, streams, error))
            return error;
        FailureDetail = "Overwrite: target contains named data streams";
        if (!streams.empty())
            return ERROR_NOT_SUPPORTED;
        FailureDetail = nullptr;
        return ERROR_SUCCESS;
    }

    // Retain the source archive against changes and the approved target
    // against ordinary writes and deletion throughout the modal decision,
    // decoding and publication. Reuse the archive lock across the batch;
    // each target retains its own original identity and recovery state.
    DWORD ConfirmOverwrite(File& file, const std::wstring& displayPath,
                           const SalamanderSdk::UnicodeArchiveMemberV1& member,
                           CSalamanderForOperationsAbstract* operations,
                           const WCHAR* archivePath, bool& skipped)
    {
        DWORD error = ERROR_SUCCESS;
        if (ArchiveReadLock == INVALID_HANDLE_VALUE)
        {
            FailureDetail = "Overwrite: validate archive path";
            std::wstring extendedArchive;
            if (!Salamander::TryMakeExtendedLengthPath(archivePath, extendedArchive, error))
                return error;
            FailureDetail = "Overwrite: open archive read lock";
            ArchiveReadLock = CreateFileW(extendedArchive.c_str(), GENERIC_READ, FILE_SHARE_READ,
                                          nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
            if (ArchiveReadLock == INVALID_HANDLE_VALUE)
                return GetLastError();
        }
        FailureDetail = "Overwrite: inspect locked archive identity";
        BY_HANDLE_FILE_INFORMATION archiveInfo{};
        if (!GetFileInformationByHandle(ArchiveReadLock, &archiveInfo))
            return GetLastError();
        if (!Salamander::UnicodeFileOperationsDetail::HasRegularFileIdentity(archiveInfo))
            return ERROR_FILE_INVALID;

        FailureDetail = "Overwrite: open existing target";
        file.Original = CreateFileW(file.Target.c_str(), GENERIC_READ | DELETE, FILE_SHARE_READ,
                                    nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        if (file.Original == INVALID_HANDLE_VALUE)
            return GetLastError();
        FailureDetail = "Overwrite: inspect existing target identity";
        if (!GetFileInformationByHandle(file.Original, &file.OriginalInfo))
            return GetLastError();
        if (!Salamander::UnicodeFileOperationsDetail::HasRegularFileIdentity(file.OriginalInfo) ||
            Salamander::UnicodeFileOperationsDetail::IsSameRegularFile(archiveInfo, file.OriginalInfo))
            return ERROR_FILE_INVALID;

        file.DialogParent = operations->ProgressGetHWND();
        FailureDetail = "Overwrite: legacy confirmation";
        if (Policy == OverwritePolicy::SkipAll)
        {
            skipped = true;
            return ERROR_SUCCESS;
        }
        if (Configuration.CnfrmFileOver && Policy == OverwritePolicy::Ask)
        {
            char oldInfo[500], newInfo[500];
            const auto& original = file.OriginalInfo;
            const ULONGLONG oldSize = (static_cast<ULONGLONG>(original.nFileSizeHigh) << 32) |
                                      original.nFileSizeLow;
            OverwriteInfo(oldInfo, oldSize, &original.ftLastWriteTime, original.dwFileAttributes);
            OverwriteInfo(newInfo, member.UnpackedSize,
                          member.LastWriteDefined ? &member.LastWrite : nullptr,
                          member.AttributesDefined ? member.Attributes : 0);
            COverwriteDlg dialog(file.DialogParent, "", oldInfo, "", newInfo);
            // SafeFileCreate passes the existing destination as the first
            // record and the incoming archive member as the second.
            dialog.SourceNameW = displayPath.c_str();
            dialog.TargetNameW = member.Path;
            const INT_PTR decision = dialog.Execute();
            if (decision == IDB_SKIP || decision == IDB_SKIPALL)
            {
                if (decision == IDB_SKIPALL)
                    Policy = OverwritePolicy::SkipAll;
                skipped = true;
                return ERROR_SUCCESS;
            }
            if (decision != IDYES && decision != IDB_ALL)
                return ERROR_CANCELLED;
            if (decision == IDB_ALL)
                Policy = OverwritePolicy::ReplaceAll;
        }

        // Special attributes, hardlinks and named streams must not be lost
        // through a staged replacement. Leave these cases safely unsupported.
        BY_HANDLE_FILE_INFORMATION checked{};
        error = CheckOrdinaryTarget(file.Original, checked);
        if (error != ERROR_SUCCESS)
            return error;
        return operations->ProgressAddSize(0, TRUE) ? ERROR_SUCCESS : ERROR_CANCELLED;
    }

    static DWORD ReadReplacementSecurity(HANDLE handle, std::vector<BYTE>& bytes)
    {
        const SECURITY_INFORMATION security = OWNER_SECURITY_INFORMATION |
            GROUP_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION;
        DWORD needed = 0;
        if (GetKernelObjectSecurity(handle, security, nullptr, 0, &needed) ||
            GetLastError() != ERROR_INSUFFICIENT_BUFFER || needed == 0)
            return ERROR_INVALID_DATA;
        bytes.resize(needed);
        if (!GetKernelObjectSecurity(handle, security, bytes.data(),
                                     static_cast<DWORD>(bytes.size()), &needed))
            return GetLastError();
        if (!needed || needed > bytes.size())
            return ERROR_INVALID_DATA;
        bytes.resize(needed);
        return ERROR_SUCCESS;
    }

    // Validate the approved target and prepare the owned staging metadata
    // without changing any final pathname. Run for every replacement before
    // the first publication, and again immediately before its own rename.
    DWORD PrepareReplacement(File& file)
    {
        BY_HANDLE_FILE_INFORMATION current{};
        DWORD error = CheckOrdinaryTarget(file.Original, current);
        if (error != ERROR_SUCCESS)
            return error;
        FailureDetail = "Overwrite: original target identity changed";
        if (!Salamander::UnicodeFileOperationsDetail::IsSameRegularFile(file.OriginalInfo, current))
            return ERROR_FILE_INVALID;

        // Verify the live name still denotes the locked object. Do not
        // convert to an ANSI path or overwrite a concurrent replacement.
        FailureDetail = "Overwrite: verify live target name";
        const HANDLE live = CreateFileW(file.Target.c_str(), FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
            OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        if (live == INVALID_HANDLE_VALUE)
            return GetLastError();
        BY_HANDLE_FILE_INFORMATION liveInfo{};
        const BOOL inspected = GetFileInformationByHandle(live, &liveInfo);
        const DWORD inspectError = inspected ? ERROR_SUCCESS : GetLastError();
        CloseHandle(live);
        if (!inspected)
            return inspectError;
        if (!Salamander::UnicodeFileOperationsDetail::IsSameRegularFile(current, liveInfo))
            return ERROR_FILE_INVALID;

        // Do not silently substitute different ownership/access permissions
        // when replacing the original with a freshly created staging file.
        std::vector<BYTE> oldSecurity, newSecurity;
        FailureDetail = "Overwrite: read original owner/group/DACL";
        error = ReadReplacementSecurity(file.Original, oldSecurity);
        if (error != ERROR_SUCCESS)
            return error;
        FailureDetail = "Overwrite: read staged owner/group/DACL";
        error = ReadReplacementSecurity(file.Handle, newSecurity);
        if (error != ERROR_SUCCESS)
            return error;
        FailureDetail = "Overwrite: original and staged security descriptor bytes differ";
        if (oldSecurity != newSecurity)
            return ERROR_NOT_SUPPORTED;
        FailureDetail = "Overwrite: preserve original creation/access time";
        if (!SetFileTime(file.Handle, &current.ftCreationTime, &current.ftLastAccessTime, nullptr))
            return GetLastError();

        FailureDetail = nullptr;
        return ERROR_SUCCESS;
    }

    // No overwrite-by-name. Rename the exact approved old object aside
    // using its retained handle; publish the fully decoded staging object
    // with no-replace. If publication fails, restore the old object with
    // no-replace or keep it under its explicitly reported recovery name.
    // Allocate all buffers before moving either object.
    DWORD PublishReplacement(File& file, DWORD& published)
    {
        const DWORD error = PrepareReplacement(file);
        if (error != ERROR_SUCCESS)
            return error;

        const DWORD publicationError = file.Recovery.Publish(
            [&]() -> DWORD {
                FailureDetail = "Overwrite: move original to recovery name";
                return Salamander::RenameArchiveObject(file.Original, file.RecoveryRename);
            },
            [&]() -> DWORD {
                FailureDetail = "Overwrite: publish staging file (no replace)";
                return Salamander::RenameArchiveObject(file.Handle, file.DestinationRename);
            },
            [&]() -> DWORD {
                const DWORD rollbackError = Salamander::RenameArchiveObject(file.Original, file.DestinationRename);
                if (rollbackError != ERROR_SUCCESS)
                    FailureDetail = "Overwrite: restore original after publication failure";
                return rollbackError;
            });
        if (publicationError != ERROR_SUCCESS)
            return publicationError;

        file.Published = true;
        ++published;
        // The original remains recoverable until the entire batch succeeds.
        return ERROR_SUCCESS;
    }

    void RollbackPublishedFiles(DWORD& published) noexcept
    {
        for (auto file = Files.rbegin(); file != Files.rend(); ++file)
        {
            const DWORD error = Salamander::RollbackPublishedArchiveFile(
                file->Published, published, file->Recovery,
                [&]() { return Salamander::RenameArchiveObject(file->Handle, file->StagingRename); },
                [&]() { return Salamander::RenameArchiveObject(file->Original, file->DestinationRename); });
            if (error != ERROR_SUCCESS)
                RecordCleanupError(RollbackError, error);
            // An original whose immediate restore failed was never published.
            // Preserve its recovery name too; do not remove its parent tree.
            if (file->Published || file->Recovery.OriginalAtRecoveryPath)
                KeepDirectories = true;
        }
    }

    DWORD PinOneDirectory(const std::wstring& path)
    {
        if (Parents.find(path) != Parents.end())
            return ERROR_SUCCESS;
        std::wstring extended;
        DWORD error = ERROR_SUCCESS;
        if (!Salamander::TryMakeExtendedLengthPath(path.c_str(), extended, error))
            return error;
        auto& handle = Parents.emplace(path, INVALID_HANDLE_VALUE).first->second;
        handle = CreateFileW(extended.c_str(), FILE_LIST_DIRECTORY | FILE_READ_ATTRIBUTES,
                             FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
                             FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
        if (handle == INVALID_HANDLE_VALUE)
            return GetLastError();
        BY_HANDLE_FILE_INFORMATION info{};
        if (!GetFileInformationByHandle(handle, &info))
            return GetLastError();
        if (!(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
            (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
            return ERROR_ACCESS_DENIED;
        return ERROR_SUCCESS;
    }

    DWORD PinParents(const std::wstring& path)
    {
        // path was validated by Utf16DiskPath. Open from the drive/share
        // root downwards, never treating a share name as a disk directory.
        std::size_t root = 3;
        if (path[0] == L'\\')
        {
            const auto serverEnd = path.find(L'\\', 2);
            root = path.find(L'\\', serverEnd + 1);
            if (root == std::wstring::npos)
                return ERROR_INVALID_NAME;
        }
        const auto last = path.find_last_of(L'\\');
        if (last == std::wstring::npos || last + 1 == path.size())
            return ERROR_INVALID_NAME;
        const auto parentEnd = last < root ? root : last;
        DWORD error = PinOneDirectory(path.substr(0, root));
        if (error != ERROR_SUCCESS)
            return error;
        std::size_t start = root;
        if (start < path.size() && path[start] == L'\\')
            ++start;
        while (start < parentEnd)
        {
            const auto end = path.find(L'\\', start);
            if (end == std::wstring::npos || end > parentEnd)
                return ERROR_INVALID_NAME;
            error = PinOneDirectory(path.substr(0, end));
            if (error != ERROR_SUCCESS)
                return error;
            start = end + 1;
        }
        return ERROR_SUCCESS;
    }

    static void RecordCleanupError(DWORD& error, DWORD candidate)
    {
        if (error == ERROR_SUCCESS)
            error = candidate ? candidate : ERROR_GEN_FAILURE;
    }

public:
    CUnicodeArchiveStagingBatch() = default;
    CUnicodeArchiveStagingBatch(const CUnicodeArchiveStagingBatch&) = delete;
    CUnicodeArchiveStagingBatch& operator=(const CUnicodeArchiveStagingBatch&) = delete;
    ~CUnicodeArchiveStagingBatch() { Close(); }

    const char* GetFailureDetail() const { return FailureDetail; }
    bool IsSkipped(std::size_t index) const { return Files[index].Skipped; }

    DWORD PrepareDirectories(const std::vector<Salamander::UnicodeArchiveExtractionEntry>& plan,
                             const std::wstring& prefix, CSalamanderForOperationsAbstract* operations)
    {
        Directories.reserve(plan.size());
        for (const auto& entry : plan)
        {
            if (!entry.IsDirectory)
                continue;
            if (!operations->ProgressAddSize(0, TRUE))
                return ERROR_CANCELLED;
            const auto path = prefix + entry.RelativePath;
            DWORD error = PinParents(path);
            if (error != ERROR_SUCCESS)
                return error;
            const auto insertion = Parents.emplace(path, INVALID_HANDLE_VALUE);
            if (!insertion.second)
                return ERROR_ALREADY_EXISTS;
            auto& handle = insertion.first->second;
            error = Salamander::CreateOwnedUnicodeDirectory(path, handle);
            if ((error == ERROR_ALREADY_EXISTS || error == ERROR_FILE_EXISTS) &&
                handle == INVALID_HANDLE_VALUE)
            {
                // An existing directory is a borrowed parent, not an owned
                // output. Pin and validate it without following a reparse
                // point; never apply archive metadata or delete it on cleanup.
                Parents.erase(insertion.first);
                error = PinOneDirectory(path);
                if (error != ERROR_SUCCESS)
                    return error;
                continue;
            }
            if (error != ERROR_SUCCESS)
                return error;
            Directories.push_back({&handle, entry.HasMember ? &entry.Member.Metadata : nullptr});
        }
        return ERROR_SUCCESS;
    }

    DWORD Prepare(const SalamanderSdk::UnicodeArchiveMemberV1* expected,
                  const WCHAR* const* targets, DWORD count, std::vector<HANDLE>& handles,
                  CSalamanderForOperationsAbstract* operations = nullptr,
                  const WCHAR* archivePath = nullptr)
    {
        if (!expected || !targets || !count || count > INT_MAX)
            return ERROR_INVALID_PARAMETER;
        Files.resize(count);
        handles.resize(count, INVALID_HANDLE_VALUE);
        std::map<DWORD, bool> indices;

        // Validate the entire target set and pin existing parents before
        // creating any output. No path chosen here is an ANSI alias.
        for (DWORD i = 0; i < count; ++i)
        {
            if (!targets[i] || !*targets[i] ||
                expected[i].Size != sizeof(expected[i]) || !expected[i].Path || !*expected[i].Path ||
                expected[i].IsDirectory || expected[i].IsAnti ||
                !indices.emplace(expected[i].Index, true).second)
                return ERROR_INVALID_PARAMETER;

            const std::wstring path(targets[i]);
            Salamander::Utf16DiskPath validated;
            Salamander::Utf16PathError pathError;
            if (!Salamander::Utf16DiskPath::TryCreateAbsolute(
                    std::u16string(path.begin(), path.end()), validated, pathError))
                return pathError == Salamander::Utf16PathError::PathTooLong ||
                       pathError == Salamander::Utf16PathError::ComponentTooLong ?
                           ERROR_FILENAME_EXCED_RANGE : ERROR_INVALID_NAME;

            auto& target = Files[i].Target;
            DWORD error = ERROR_SUCCESS;
            if (!Salamander::TryMakeExtendedLengthPath(path.c_str(), target, error))
                return error;
            if (!TargetNames.emplace(target, true).second)
                return ERROR_ALREADY_EXISTS;
            error = PinParents(path);
            if (error != ERROR_SUCCESS)
                return error;

        }

        // Inspect each selected parent once, before acquiring overwrite
        // locks or decoding bytes. Records are untrusted observations only.
        // Never retire, restore or replace an object based on a record.
        std::map<std::wstring, bool, OrdinalNameLess> inspectedParents;
        for (const auto& file : Files)
        {
            const auto parent = file.Target.substr(0, file.Target.find_last_of(L'\\') + 1);
            if (!inspectedParents.emplace(parent, true).second)
                continue;
            Salamander::ArchiveRecoveryInspection inspection;
            FailureDetail = "Archive: inspect existing recovery records";
            const DWORD error = Salamander::FindArchiveRecoveryConflict(parent,
                [&](const std::wstring& name) -> const std::wstring* {
                    const auto match = TargetNames.find(name);
                    return match == TargetNames.end() ? nullptr : &match->first;
                }, inspection);
            if (error != ERROR_SUCCESS)
                return error;
            if (inspection.State != Salamander::ArchiveRecoveryState::None)
            {
                FailureDetail = inspection.ArchivedRecord
                    ? "Archive: selected destination is a reserved archived recovery name"
                    : "Archive: selected destination has an unresolved recovery record";
                const std::wstring message = std::wstring(inspection.ArchivedRecord
                    ? L"An archived recovery record protects this reserved artifact name.\n\n"
                    : L"An earlier archive extraction left a recovery record.\n\n") +
                    inspection.RecordPath + L"\n\nSelected destination:\n" + inspection.Target +
                    L"\n\n" + (inspection.ArchivedRecord
                        ? L"The selected destination is a reserved recovery artifact name."
                        : Salamander::DescribeArchiveRecoveryState(inspection.State)) +
                    L"\n\nNo recovery files were changed. Inspect the record and files before retrying.";
                MessageBoxW(operations ? operations->ProgressGetHWND() : nullptr,
                    message.c_str(), L"Copy Error", MB_OK | MB_ICONWARNING);
                return ERROR_FILE_EXISTS;
            }
            FailureDetail = nullptr;
        }

        for (DWORD i = 0; i < count; ++i)
        {
            const auto& target = Files[i].Target;
            const std::wstring path(targets[i]);
            DWORD error = ERROR_SUCCESS;
            if (GetFileAttributesW(target.c_str()) != INVALID_FILE_ATTRIBUTES)
            {
                if (!operations || !archivePath)
                    return ERROR_FILE_EXISTS;
                error = ConfirmOverwrite(Files[i], path, expected[i], operations, archivePath, Files[i].Skipped);
                if (error != ERROR_SUCCESS)
                    return error;
                FailureDetail = nullptr;
            }
            else
            {
                error = GetLastError();
                if (error != ERROR_FILE_NOT_FOUND)
                    return error;
            }
        }

        // CREATE_NEW is the ownership boundary. Never reopen or delete a
        // name that we failed to create. The handle is kept until cleanup
        // or publication, so incomplete bytes never occupy a final name.
        static std::atomic<unsigned long long> sequence{0};
        for (DWORD i = 0; i < count; ++i)
        {
            auto& file = Files[i];
            if (file.Skipped)
                continue;
            const auto slash = file.Target.find_last_of(L'\\');
            const std::wstring parent = file.Target.substr(0, slash + 1);
            for (unsigned attempt = 0; attempt < 16; ++attempt)
            {
                WCHAR name[80];
                if (swprintf_s(name, L".opensal-7z-%08lX-%016llX-%016llX.tmp",
                               static_cast<unsigned long>(GetCurrentProcessId()),
                               static_cast<unsigned long long>(GetTickCount64()),
                               ++sequence) <= 0)
                    return ERROR_INVALID_DATA;
                const auto temporary = parent + name;
                if (temporary.size() >= 32767)
                    return ERROR_FILENAME_EXCED_RANGE;
                if (TargetNames.find(temporary) != TargetNames.end())
                    continue;
                if (file.Original != INVALID_HANDLE_VALUE)
                {
                    file.RecoveryPath = temporary + L".previous";
                    if (file.RecoveryPath.size() >= 32767)
                        return ERROR_FILENAME_EXCED_RANGE;
                    file.RecoveryRecordPath = temporary + L".record";
                    if (TargetNames.find(file.RecoveryPath) != TargetNames.end() ||
                        TargetNames.find(file.RecoveryRecordPath) != TargetNames.end())
                        continue;
                }

                file.Handle = CreateFileW(temporary.c_str(),
                                          GENERIC_WRITE | DELETE | FILE_READ_ATTRIBUTES | FILE_WRITE_ATTRIBUTES,
                                          0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL |
                                          FILE_FLAG_OPEN_REPARSE_POINT, NULL);
                if (file.Handle != INVALID_HANDLE_VALUE)
                {
                    // Reserve every rename buffer while the staging name is
                    // still private. Rollback itself must not allocate.
                    file.StagingRename = Salamander::MakeArchiveNoReplaceRename(temporary);
                    file.DestinationRename = Salamander::MakeArchiveNoReplaceRename(file.Target);
                    if (file.Original != INVALID_HANDLE_VALUE)
                    {
                        file.StagingPath = temporary;
                        file.RecoveryRename = Salamander::MakeArchiveNoReplaceRename(file.RecoveryPath);
                        file.RecoveryMessage = L"The original destination was preserved at this recovery path:\n\n" +
                            file.RecoveryPath + L"\n\nOriginal destination:\n" + file.Target +
                            L"\n\nRecovery record:\n" + file.RecoveryRecordPath;
                    }
                    break;
                }
                const DWORD error = GetLastError();
                if (error != ERROR_FILE_EXISTS && error != ERROR_ALREADY_EXISTS)
                    return error;
            }
            if (file.Handle == INVALID_HANDLE_VALUE)
                return ERROR_ALREADY_EXISTS;
            handles[i] = file.Handle;
        }
        return ERROR_SUCCESS;
    }

    DWORD Publish(const SalamanderSdk::UnicodeArchiveMemberV1* expected, DWORD& published)
    {
        // Apply supported metadata before the first destination is made
        // visible. The decoder and host sink have already checked size,
        // member completion and flushed the staged bytes.
        for (std::size_t i = 0; i < Files.size(); ++i)
        {
            auto& file = Files[i];
            if (file.Skipped)
                continue;
            const auto& member = expected[i];
            if (member.LastWriteDefined &&
                !SetFileTime(file.Handle, NULL, NULL, &member.LastWrite))
                return GetLastError();
            if (member.AttributesDefined)
            {
                FILE_BASIC_INFO info{};
                info.FileAttributes = member.Attributes &
                    (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN |
                     FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_ARCHIVE);
                if (!info.FileAttributes)
                    info.FileAttributes = FILE_ATTRIBUTE_NORMAL;
                if (!SetFileInformationByHandle(file.Handle, FileBasicInfo, &info, sizeof(info)))
                    return GetLastError();
            }
        }

        // Reject predictable replacement failures across the entire batch
        // before any final file is published. In particular, a later ACL
        // mismatch must not leave an earlier approved target overwritten.
        // Skipped targets never enter replacement preparation.
        for (auto& file : Files)
        {
            if (file.Skipped || file.Original == INVALID_HANDLE_VALUE)
                continue;
            const DWORD error = PrepareReplacement(file);
            if (error != ERROR_SUCCESS)
                return error;
        }

        // Persist the mapping for every approved original before moving
        // any final name. A terminated process cannot show RecoveryMessage.
        // Records are intent only; stale records must never authorize a rename.
        for (auto& file : Files)
        {
            if (file.Skipped || file.Original == INVALID_HANDLE_VALUE)
                continue;
            FailureDetail = "Overwrite: create and flush recovery record";
            const DWORD error = Salamander::CreateArchiveRecoveryRecord(file.RecoveryRecordPath,
                file.Target, file.StagingPath, file.RecoveryPath, file.Original, file.Handle,
                file.RecoveryRecord);
            if (error != ERROR_SUCCESS)
                return error;
        }
        FailureDetail = nullptr;

        // Keep every approved original until all file renames and directory
        // metadata succeed. On a pre-retirement error, try reverse rollback;
        // never replace an occupied name or delete a foreign file.
        return Salamander::CompleteArchivePublicationWithRollback(
            [&]() -> DWORD {
                for (auto& file : Files)
                {
                    if (file.Skipped)
                        continue;
                    if (file.Original != INVALID_HANDLE_VALUE)
                    {
                        const DWORD error = PublishReplacement(file, published);
                        if (error != ERROR_SUCCESS)
                            return error;
                        FailureDetail = nullptr;
                    }
                    else
                    {
                        const DWORD error = Salamander::RenameArchiveObject(file.Handle, file.DestinationRename);
                        if (error != ERROR_SUCCESS)
                            return error;
                        file.Published = true;
                        ++published;
                    }
                }
                return ERROR_SUCCESS;
            },
            [&]() -> DWORD {
                // Child file publication updates parent timestamps, so directory
                // metadata belongs after the file commits, in reverse tree order.
                for (auto dir = Directories.rbegin(); dir != Directories.rend(); ++dir)
                {
                    const auto* member = dir->Metadata;
                    if (member == nullptr)
                        continue;
                    if (member->LastWriteDefined && !SetFileTime(*dir->Handle, nullptr, nullptr, &member->LastWrite))
                        return GetLastError();
                    if (member->AttributesDefined)
                    {
                        FILE_BASIC_INFO info{};
                        info.FileAttributes = member->Attributes &
                            (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_ARCHIVE);
                        if (!info.FileAttributes)
                            info.FileAttributes = FILE_ATTRIBUTE_NORMAL;
                        if (!SetFileInformationByHandle(*dir->Handle, FileBasicInfo, &info, sizeof(info)))
                            return GetLastError();
                    }
                }
                KeepDirectories = true;
                return ERROR_SUCCESS;
            },
            [&]() -> DWORD {
                for (auto& file : Files)
                {
                    const DWORD error = file.Recovery.Retire([&]() -> DWORD {
                        // Only the retained original handle may be disposed.
                        FailureDetail = "Overwrite: remove original recovery object after publication";
                        FILE_DISPOSITION_INFO remove{TRUE};
                        return SetFileInformationByHandle(file.Original, FileDispositionInfo,
                            &remove, sizeof(remove)) ? ERROR_SUCCESS : GetLastError();
                    });
                    if (error != ERROR_SUCCESS)
                        return error;
                }
                FailureDetail = nullptr;
                return ERROR_SUCCESS;
            },
            [&]() noexcept { RollbackPublishedFiles(published); });
    }

    DWORD Close() noexcept
    {
        DWORD error = RollbackError;
        RollbackError = ERROR_SUCCESS;
        for (auto& file : Files)
        {
            bool preserveRecord = file.Recovery.OriginalAtRecoveryPath;
            if (file.Original != INVALID_HANDLE_VALUE)
            {
                // On partial publication, failed rollback or retirement,
                // preserve and report every original still at its recovery name.
                // The message was allocated before moving the original.
                if (file.Recovery.OriginalAtRecoveryPath)
                    MessageBoxW(file.DialogParent, file.RecoveryMessage.c_str(), L"Copy Error", MB_OK | MB_ICONWARNING);
                if (!CloseHandle(file.Original))
                {
                    RecordCleanupError(error, GetLastError());
                    preserveRecord = true;
                }
                file.Original = INVALID_HANDLE_VALUE;
            }
            // Only retire the owned intent after the original is resolved
            // and its handle is closed. Leave it on unresolved rollback.
            const DWORD recordError = Salamander::CloseArchiveRecoveryRecord(file.RecoveryRecord, preserveRecord);
            if (recordError != ERROR_SUCCESS)
                RecordCleanupError(error, recordError);
            if (preserveRecord || recordError != ERROR_SUCCESS)
                KeepDirectories = true;
            if (file.Handle == INVALID_HANDLE_VALUE)
                continue;
            if (!file.Published)
            {
                // Metadata may have made this OWNED object read-only.
                // Discard via the original handle, never by its pathname.
                FILE_BASIC_INFO basic{};
                basic.FileAttributes = FILE_ATTRIBUTE_NORMAL;
                if (!SetFileInformationByHandle(file.Handle, FileBasicInfo, &basic, sizeof(basic)))
                    RecordCleanupError(error, GetLastError());
                FILE_DISPOSITION_INFO remove{TRUE};
                if (!SetFileInformationByHandle(file.Handle, FileDispositionInfo, &remove, sizeof(remove)))
                    RecordCleanupError(error, GetLastError());
            }
            if (!CloseHandle(file.Handle))
                RecordCleanupError(error, GetLastError());
            file.Handle = INVALID_HANDLE_VALUE;
        }
        if (!KeepDirectories)
        {
            for (auto dir = Directories.rbegin(); dir != Directories.rend(); ++dir)
            {
                HANDLE& handle = *dir->Handle;
                if (handle == INVALID_HANDLE_VALUE)
                    continue;
                FILE_BASIC_INFO basic{};
                basic.FileAttributes = FILE_ATTRIBUTE_NORMAL;
                if (!SetFileInformationByHandle(handle, FileBasicInfo, &basic, sizeof(basic)))
                    RecordCleanupError(error, GetLastError());
                FILE_DISPOSITION_INFO remove{TRUE};
                if (!SetFileInformationByHandle(handle, FileDispositionInfo, &remove, sizeof(remove)))
                    RecordCleanupError(error, GetLastError());
                if (!CloseHandle(handle))
                    RecordCleanupError(error, GetLastError());
                handle = INVALID_HANDLE_VALUE;
            }
        }
        for (auto& parent : Parents)
        {
            if (parent.second != INVALID_HANDLE_VALUE)
            {
                if (!CloseHandle(parent.second))
                    RecordCleanupError(error, GetLastError());
                parent.second = INVALID_HANDLE_VALUE;
            }
        }
        if (ArchiveReadLock != INVALID_HANDLE_VALUE)
        {
            if (!CloseHandle(ArchiveReadLock))
                RecordCleanupError(error, GetLastError());
            ArchiveReadLock = INVALID_HANDLE_VALUE;
        }
        return error;
    }
};
} // namespace

DWORD CPluginData::TryExtractArchiveFilesToNewTargetsW(CSalamanderForOperationsAbstract* operations,
                                                        const WCHAR* archivePath,
                                                        const SalamanderSdk::UnicodeArchiveMemberV1* expected,
                                                        const WCHAR* const* targets, DWORD count,
                                                        DWORD& publishedCount, DWORD& cleanupError)
{
    publishedCount = 0;
    cleanupError = ERROR_SUCCESS;
    if (!operations || !operations->ProgressGetHWND() || !archivePath || !*archivePath)
        return ERROR_INVALID_PARAMETER;
    CUnicodeArchiveStagingBatch batch;
    DWORD result = ERROR_SUCCESS;
    try
    {
        std::vector<HANDLE> handles;
        result = batch.Prepare(expected, targets, count, handles);
        if (result == ERROR_SUCCESS)
            result = TryExtractArchiveFilesW(operations, archivePath, expected, handles.data(), count);
        if (result == ERROR_SUCCESS)
            result = batch.Publish(expected, publishedCount);
    }
    catch (const std::bad_alloc&)
    {
        result = ERROR_NOT_ENOUGH_MEMORY;
    }
    catch (...)
    {
        result = ERROR_INVALID_DATA;
    }
    cleanupError = batch.Close();
    return result != ERROR_SUCCESS ? result : cleanupError;
}

DWORD CPluginData::TryExtractArchiveSelectionW(CSalamanderForOperationsAbstract* operations,
                                               const Salamander::UnicodeArchiveSnapshot& snapshot,
                                               std::size_t directory,
                                               const std::vector<Salamander::UnicodeArchivePanelRow>& selected,
                                               const WCHAR* targetDirectory,
                                               DWORD& publishedCount, DWORD& cleanupError,
                                               DWORD& skippedCount, const char*& failureDetail)
{
    publishedCount = 0;
    cleanupError = ERROR_SUCCESS;
    skippedCount = 0;
    failureDetail = nullptr;
    if (!operations || !operations->ProgressGetHWND() || !targetDirectory ||
        !*targetDirectory || snapshot.ArchivePath().empty())
        return ERROR_INVALID_PARAMETER;

    try
    {
        std::wstring root(targetDirectory);
        std::vector<Salamander::UnicodeArchiveExtractionEntry> plan;
        DWORD error = snapshot.BuildExtractionPlan(directory, selected, root, plan);
        if (error != ERROR_SUCCESS)
            return error;
        if (plan.empty() || plan.size() > INT_MAX)
            return ERROR_INVALID_DATA;

        bool hasDirectories = false;
        for (const auto& entry : plan)
        {
            hasDirectories |= entry.IsDirectory;
            if (entry.RelativePath.empty() || (!entry.IsDirectory && !entry.HasMember))
                return ERROR_INVALID_DATA;
        }
        struct ArchiveLock
        {
            HANDLE Handle = INVALID_HANDLE_VALUE;
            ~ArchiveLock() { if (Handle != INVALID_HANDLE_VALUE) CloseHandle(Handle); }
        } archive;
        if (hasDirectories)
        {
            std::wstring archivePath;
            if (!Salamander::TryMakeExtendedLengthPath(snapshot.ArchivePath().c_str(), archivePath, error))
                return error;
            archive.Handle = CreateFileW(archivePath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
            if (archive.Handle == INVALID_HANDLE_VALUE)
                return GetLastError();
            BY_HANDLE_FILE_INFORMATION info{};
            if (!GetFileInformationByHandle(archive.Handle, &info))
                return GetLastError();
            if (!Salamander::UnicodeFileOperationsDetail::HasRegularFileIdentity(info))
                return ERROR_FILE_INVALID;

            // Validate directory-only selections too. Keep this archive
            // open against writes and replacement until publication ends.
            Salamander::UnicodeArchiveSnapshot current;
            error = TryListArchiveMembersW(snapshot.ArchivePath().c_str(), current);
            if (error != ERROR_SUCCESS)
                return error;
            const auto same = [](const auto& lhs, const auto& rhs) {
                const auto& a = lhs.Metadata;
                const auto& b = rhs.Metadata;
                return lhs.Path == rhs.Path && a.Index == b.Index &&
                    a.UnpackedSize == b.UnpackedSize && a.PackedSize == b.PackedSize &&
                    a.PackedSizeDefined == b.PackedSizeDefined &&
                    a.LastWriteDefined == b.LastWriteDefined &&
                    (!a.LastWriteDefined || CompareFileTime(&a.LastWrite, &b.LastWrite) == 0) &&
                    a.AttributesDefined == b.AttributesDefined &&
                    (!a.AttributesDefined || a.Attributes == b.Attributes) &&
                    a.IsDirectory == b.IsDirectory && a.IsEncrypted == b.IsEncrypted && a.IsAnti == b.IsAnti;
            };
            const auto& oldMembers = snapshot.Members();
            const auto& newMembers = current.Members();
            if (!std::equal(oldMembers.begin(), oldMembers.end(), newMembers.begin(), newMembers.end(), same))
                return ERROR_FILE_INVALID;
        }

        // All strings are owned until the synchronous decoder returns.
        // Restore borrowed Metadata.Path from the original record, never
        // from the display name or the destination filename.
        std::vector<SalamanderSdk::UnicodeArchiveMemberV1> expected;
        std::vector<std::wstring> targetPaths;
        std::vector<const WCHAR*> targets;
        std::vector<bool> topLevelFiles;
        expected.reserve(plan.size());
        targetPaths.reserve(plan.size());
        targets.reserve(plan.size());
        topLevelFiles.reserve(plan.size());
        if (root.back() != L'\\')
            root += L'\\';
        for (const auto& entry : plan)
        {
            if (entry.IsDirectory)
                continue;
            auto member = entry.Member.Metadata;
            member.Path = entry.Member.Path.c_str();
            expected.push_back(member);

            targetPaths.push_back(root + entry.RelativePath);
            topLevelFiles.push_back(entry.RelativePath.find(L'\\') == std::wstring::npos);
        }
        for (const auto& path : targetPaths)
            targets.push_back(path.c_str());

        CUnicodeArchiveStagingBatch batch;
        const char* phase = "Archive: prepare directories/staging/overwrite";
        DWORD skippedRows = 0;
        try
        {
            if (hasDirectories)
                error = batch.PrepareDirectories(plan, root, operations);
            const DWORD count = static_cast<DWORD>(expected.size());
            std::vector<HANDLE> handles;
            if (error == ERROR_SUCCESS && count)
                error = batch.Prepare(expected.data(), targets.data(), count, handles,
                                      operations, snapshot.ArchivePath().c_str());

            // The decoder receives only approved members. Keep the full
            // indexed plan for publication and exact target ownership.
            if (error == ERROR_SUCCESS && count)
            {
                phase = "Archive: decode selected members into staging";
                std::vector<SalamanderSdk::UnicodeArchiveMemberV1> active;
                std::vector<HANDLE> activeHandles;
                active.reserve(count);
                activeHandles.reserve(count);
                for (DWORD i = 0; i < count; ++i)
                {
                    if (batch.IsSkipped(i))
                    {
                        // The panel counts selected rows, not their children.
                        if (topLevelFiles[i])
                            ++skippedRows;
                        continue;
                    }
                    active.push_back(expected[i]);
                    activeHandles.push_back(handles[i]);
                }
                if (!active.empty())
                    error = TryExtractArchiveFilesW(operations, snapshot.ArchivePath().c_str(),
                                                    active.data(), activeHandles.data(),
                                                    static_cast<DWORD>(active.size()));
            }
            if (error == ERROR_SUCCESS)
            {
                phase = "Archive: publish verified staging";
                if (!operations->ProgressAddSize(0, TRUE))
                    error = ERROR_CANCELLED;
                else
                    error = batch.Publish(expected.data(), publishedCount);
            }
        }
        catch (const std::bad_alloc&)
        {
            error = ERROR_NOT_ENOUGH_MEMORY;
        }
        catch (...)
        {
            error = ERROR_INVALID_DATA;
        }
        cleanupError = batch.Close();
        if (error != ERROR_SUCCESS)
            failureDetail = batch.GetFailureDetail() ? batch.GetFailureDetail() : phase;
        else if (cleanupError != ERROR_SUCCESS)
            failureDetail = "Archive: close staging/locks";
        if (error == ERROR_SUCCESS && cleanupError == ERROR_SUCCESS)
        {
            // Preserve the panel contract: successful publication counts
            // selected top-level rows; on failure retain actual file count.
            skippedCount = skippedRows;
            publishedCount = static_cast<DWORD>(selected.size()) - skippedRows;
        }
        return error != ERROR_SUCCESS ? error : cleanupError;
    }
    catch (const std::bad_alloc&)
    {
        return ERROR_NOT_ENOUGH_MEMORY;
    }
    catch (...)
    {
        return ERROR_INVALID_DATA;
    }
}

DWORD CPluginData::TryCanViewFileW(const WCHAR* name, BOOL& canView, DWORD* callbackDiagnostic)
{
    canView = FALSE;
    if (callbackDiagnostic)
        *callbackDiagnostic = ERROR_SUCCESS;
    if (!name || !*name)
        return ERROR_INVALID_PARAMETER;
    if (!InitDLL(MainWindow->HWindow))
        return ERROR_DLL_INIT_FAILED;
    if (!PluginIfaceForViewer.NotEmpty())
        return ERROR_NOT_SUPPORTED;
    const auto query = reinterpret_cast<SalamanderSdk::QueryUnicodeViewer>(
        GetProcAddress(DLL, SalamanderSdk::UnicodeViewerExportName));
    if (!query)
        return ERROR_PROC_NOT_FOUND;
    SalamanderSdk::UnicodeViewerV1 extension{};
    EnterPlugin();
    const bool supported = SalamanderSdk::NegotiateUnicodeViewerV1(query, extension);
    if (supported)
    {
        SetLastError(ERROR_SUCCESS);
        canView = extension.CanViewFileW(name);
        const DWORD diagnostic = GetLastError(); // before LeavePlugin can change it
        if (!canView && callbackDiagnostic)
            *callbackDiagnostic = diagnostic;
    }
    LeavePlugin();
    return supported ? ERROR_SUCCESS : ERROR_REVISION_MISMATCH;
}

DWORD CPluginData::TryViewFileW(const WCHAR* name, int left, int top, int width, int height,
                               UINT showCmd, BOOL alwaysOnTop, BOOL returnLock,
                               HANDLE* lock, BOOL* lockOwner, int enumFilesSourceUID,
                               int enumFilesCurrentIndex, BOOL& viewed)
{
    viewed = FALSE;
    if (!name || !*name || (returnLock && (!lock || !lockOwner)))
        return ERROR_INVALID_PARAMETER;
    if (!InitDLL(MainWindow->HWindow))
        return ERROR_DLL_INIT_FAILED;
    if (!PluginIfaceForViewer.NotEmpty())
        return ERROR_NOT_SUPPORTED;
    const auto query = reinterpret_cast<SalamanderSdk::QueryUnicodeViewer>(
        GetProcAddress(DLL, SalamanderSdk::UnicodeViewerExportName));
    if (!query)
        return ERROR_PROC_NOT_FOUND;
    EnterPlugin();
    bool supported = TryViewWithNavigationW(query, PluginIface.GetInterface(), name,
        left, top, width, height, showCmd, alwaysOnTop, returnLock, lock, lockOwner,
        enumFilesSourceUID, enumFilesCurrentIndex, viewed);
    if (!supported)
    {
        SalamanderSdk::UnicodeViewerV1 extension{};
        supported = SalamanderSdk::NegotiateUnicodeViewerV1(query, extension);
        if (supported)
            viewed = extension.ViewFileW(name, left, top, width, height, showCmd,
                                         alwaysOnTop, returnLock, lock, lockOwner, NULL,
                                         enumFilesSourceUID, enumFilesCurrentIndex);
    }
    LeavePlugin();
    if (viewed && returnLock && *lock != NULL && *lockOwner)
        HANDLES_ADD(__htEvent, __hoCreateEvent, *lock);
    return supported ? ERROR_SUCCESS : ERROR_REVISION_MISMATCH;
}

CPluginFSInterfaceAbstract*
CPluginData::OpenFS(const char* fsName, int fsNameIndex)
{
    CALL_STACK_MESSAGE5("CPluginData::OpenFS(%s, %d) (%s v. %s)", fsName, fsNameIndex, DLLName, Version);
    CPluginFSInterfaceAbstract* ret = NULL;
    if (InitDLL(MainWindow->HWindow)
        /*&& PluginIfaceForFS.NotEmpty()*/) // unnecessary, because downgrade is impossible and InitDLL checks the interfaces
    {
        ret = PluginIfaceForFS.OpenFS(fsName, fsNameIndex);
#ifdef _DEBUG
        if (ret != NULL)
            OpenedFSCounter++; // increase OpenedFSCounter
#endif
    }
    return ret;
}

void CPluginData::ExecuteChangeDriveMenuItem(int panel)
{
    CALL_STACK_MESSAGE4("CPluginData::ExecuteChangeDriveMenuItem(%d) (%s v. %s)", panel, DLLName, Version);
    if (InitDLL(MainWindow->HWindow) &&
        ChDrvMenuFSItemName != NULL         // in case the plugin removed the item during this load
        /*&& PluginIfaceForFS.NotEmpty()*/) // unnecessary, because downgrade is impossible and InitDLL checks the interfaces
    {
        PluginIfaceForFS.ExecuteChangeDriveMenuItem(panel);
    }
}

BOOL CPluginData::ChangeDriveMenuItemContextMenu(HWND parent, int panel, int x, int y,
                                                 CPluginFSInterfaceAbstract* pluginFS,
                                                 const char* pluginFSName, int pluginFSNameIndex,
                                                 BOOL isDetachedFS, BOOL& refreshMenu,
                                                 BOOL& closeMenu, int& postCmd, void*& postCmdParam)
{
    CALL_STACK_MESSAGE9("CPluginData::ChangeDriveMenuItemContextMenu(, %d, %d, %d, , %s, %d, %d, , , ,) (%s v. %s)",
                        panel, x, y, pluginFSName, pluginFSNameIndex, isDetachedFS, DLLName, Version);
    if (InitDLL(parent) &&
        (pluginFS != NULL || ChDrvMenuFSItemName != NULL) // in case the plugin removed the item during this load
        /*&& PluginIfaceForFS.NotEmpty()*/)               // unnecessary, because downgrade is impossible and InitDLL checks the interfaces
    {
        return PluginIfaceForFS.ChangeDriveMenuItemContextMenu(parent, panel, x, y, pluginFS,
                                                               pluginFSName, pluginFSNameIndex,
                                                               isDetachedFS, refreshMenu,
                                                               closeMenu, postCmd, postCmdParam);
    }
    return FALSE; // error, so return "output parameters should be ignored"
}

void CPluginData::EnsureShareExistsOnServer(HWND parent, int panel, const char* server, const char* share)
{
    CALL_STACK_MESSAGE6("CPluginData::EnsureShareExistsOnServer(, %d, %s, %s) (%s v. %s)",
                        panel, server, share, DLLName, Version);
    if (InitDLL(parent, TRUE) &&     // we don't want to report possible load errors; EnsureShareExistsOnServer provides only supplementary info (if it isn't called, almost nothing happens)
        PluginIsNethood &&           // in case the plugin stops replacing Network (i.e., it does not call SetPluginIsNethood()) right during this load
        PluginIfaceForFS.NotEmpty()) // PluginIsNethood is independent of PluginIfaceForFS, so we check it separately
    {
        PluginIfaceForFS.EnsureShareExistsOnServer(panel, server, share);
    }
}

void CPluginData::GetCacheInfo(char* arcCacheTmpPath, BOOL* arcCacheOwnDelete, BOOL* arcCacheCacheCopies)
{
    CALL_STACK_MESSAGE3("CPluginData::GetCacheInfo(, ,) (%s v. %s)", DLLName, Version);
    if (InitDLL(MainWindow->HWindow) &&
        PluginIfaceForArchiver.NotEmpty()) // this part of the condition is most likely "always true"
    {
        if (ArcCacheHaveInfo) // the settings are already cached; we do not need to bother the plugin anymore
        {
            if (ArcCacheTmpPath != NULL)
                strcpy(arcCacheTmpPath, ArcCacheTmpPath);
            else
                arcCacheTmpPath[0] = 0;
            *arcCacheOwnDelete = ArcCacheOwnDelete;
            *arcCacheCacheCopies = ArcCacheCacheCopies;
        }
        else
        {
            if (!PluginIfaceForArchiver.GetCacheInfo(arcCacheTmpPath, arcCacheOwnDelete, arcCacheCacheCopies))
            {                            // default values should be used
                ArcCacheHaveInfo = TRUE; // default values are set by InitDLL()()
                arcCacheTmpPath[0] = 0;
                *arcCacheOwnDelete = FALSE;
                *arcCacheCacheCopies = TRUE;
            }
            else
            {
                int l = (int)strlen(arcCacheTmpPath);
                char* p = NULL;
                if (l > 0)
                {
                    p = (char*)malloc(l + 1);
                    if (p != NULL)
                        strcpy(p, arcCacheTmpPath);
                    else
                        TRACE_E(LOW_MEMORY);
                }
                ArcCacheOwnDelete = *arcCacheOwnDelete; // is set in every case; reason: method IsArchiverAndHaveOwnDelete()()
                if (l == 0 || p != NULL)                // with insufficient memory, the settings cannot be cached -> the plugin will be queried multiple times
                {
                    ArcCacheHaveInfo = TRUE;
                    ArcCacheTmpPath = p;
                    ArcCacheCacheCopies = *arcCacheCacheCopies;
                }
            }
        }
    }
}

void CPluginData::DeleteTmpCopy(const char* fileName, BOOL firstFile)
{
    CALL_STACK_MESSAGE5("CPluginData::DeleteTmpCopy(%s, %d) (%s v. %s)",
                        fileName, firstFile, DLLName, Version);
    if (PluginIfaceForArchiver.NotEmpty())
        PluginIfaceForArchiver.DeleteTmpCopy(fileName, firstFile);
    else
        TRACE_E("Unexpected situation in CPluginData::DeleteTmpCopy(): plugin has not interface for archiver or is not loaded!");
}

BOOL CPluginData::PrematureDeleteTmpCopy(HWND parent, int copiesCount)
{
    CALL_STACK_MESSAGE4("CPluginData::PrematureDeleteTmpCopy(, %d) (%s v. %s)",
                        copiesCount, DLLName, Version);
    if (PluginIfaceForArchiver.NotEmpty())
    {
        return PluginIfaceForArchiver.PrematureDeleteTmpCopy(parent, copiesCount);
    }
    else
    {
        TRACE_E("Unexpected situation in CPluginData::PrematureDeleteTmpCopy(): plugin has not interface for archiver or is not loaded!");
        return FALSE;
    }
}

HIMAGELIST
CPluginData::CreateImageList(BOOL gray)
{
    CIconList* srcList = NULL;
    BOOL deleteSrcList = FALSE;
    if (SupportDynMenuExt)
    {
        if (gray && PluginDynMenuIcons != NULL)
        {
            deleteSrcList = TRUE;
            srcList = new CIconList();
            if (srcList != NULL && !srcList->CreateAsCopy(PluginDynMenuIcons, TRUE))
            {
                delete srcList;
                srcList = NULL;
            }
        }
        else
            srcList = PluginDynMenuIcons;
    }
    else
        srcList = gray ? PluginIconsGray : PluginIcons;
    if (srcList == NULL)
        return NULL; // the plugin has no bitmap assigned

    HIMAGELIST ret = srcList->GetImageList();
    if (deleteSrcList)
        delete srcList;
    return ret;
}

void CPluginData::HotKeysMerge(TIndirectArray<CPluginMenuItem>* oldMenuItems)
{
    CALL_STACK_MESSAGE1("CPluginData::HotKeysMergeAndTestIntegrity()");
    if (!oldMenuItems->IsGood())
        return;

    // if the old menu had some "dirty" hot keys, transfer them to the new one by ID
    int i;
    for (i = 0; i < oldMenuItems->Count; i++)
    {
        CPluginMenuItem* oldItem = oldMenuItems->At(i);
        if (oldItem->HotKey & HOTKEY_DIRTY)
        {
            // found a dirty item, try to locate it in the new IDs
            int j;
            for (j = 0; j < MenuItems.Count; j++)
            {
                CPluginMenuItem* item = MenuItems[j];
                if (item->ID == oldItem->ID)
                {
                    // transfer the hot key
                    item->HotKey = oldItem->HotKey;
                    break;
                }
            }
        }
    }
}

void CPluginData::HotKeysEnsureIntegrity()
{
    CALL_STACK_MESSAGE1("CPluginData::HotKeysEnsureIntegrity()");

    int i;
    for (i = 0; i < MenuItems.Count; i++)
    {
        CPluginMenuItem* item = MenuItems[i];
        WORD hotKey = HOTKEY_GET(item->HotKey);
        if (hotKey == 0)
            continue;
        BOOL dirty = HOTKEY_GETDIRTY(item->HotKey);
        if (IsSalHotKey(hotKey))
        {
            // the hot key must not belong to Salamander
            item->HotKey = 0;
            TRACE_E("CPluginData::HotKeysEnsureIntegrity() hot key is already assigned to Salamander; item:" << item->Name);
        }
        else
        {
            // the hot key must not belong to another plugin
            int pluginIndex;
            int menuItemIndex;
            if (Plugins.FindHotKey(hotKey, TRUE, this, &pluginIndex, &menuItemIndex))
            {
                if (dirty) // if we have a predefined hot key, clear it on the conflicting item instead
                    Plugins.Get(pluginIndex)->MenuItems[menuItemIndex]->HotKey = 0;
                else
                    item->HotKey = 0;
            }
        }
        // within one menu the hot key must not be repeated
        if (item->HotKey != 0)
        {
            int j;
            for (j = 0; j < MenuItems.Count; j++)
            {
                if (j == i)
                    continue;
                CPluginMenuItem* item2 = MenuItems[j];
                if (HOTKEY_GET(item2->HotKey) == hotKey)
                {
                    if (dirty)
                        item2->HotKey = 0;
                    else
                        item->HotKey = 0;
                }
            }
        }
    }
}

void CPluginData::ReleasePluginDynMenuIcons()
{
    if (PluginDynMenuIcons != NULL)
    {
        delete PluginDynMenuIcons;
        PluginDynMenuIcons = NULL;
    }
}

void CPluginData::ReleaseIconOverlays()
{
    if (IconOverlaysCount > 0)
    {
        if (IconOverlays != NULL)
            for (int i = 0; i < IconOverlaysCount; i++)
            {
                if (IconOverlays[i * 3 + 0] != NULL)
                    HANDLES(DestroyIcon(IconOverlays[i * 3 + 0])); // 16x16
                if (IconOverlays[i * 3 + 1] != NULL)
                    HANDLES(DestroyIcon(IconOverlays[i * 3 + 1])); // 32x32
                if (IconOverlays[i * 3 + 2] != NULL)
                    HANDLES(DestroyIcon(IconOverlays[i * 3 + 2])); // 48x48
            }
        else
            TRACE_E("CPluginData::ReleaseIconOverlays(): unexpected situation: IconOverlaysCount is greater then 0 and IconOverlays is NULL.");
        IconOverlaysCount = 0;
    }
    if (IconOverlays != NULL)
    {
        free(IconOverlays);
        IconOverlays = NULL;
    }
}

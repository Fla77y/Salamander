#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
<#
.SYNOPSIS
    Exercises PictView through a real Salamander GUI process.
.DESCRIPTION
    Opt-in: requires an unlocked desktop and trusted installed plug-ins.
    Refuses to interact with an existing Salamander instance.
    Uses a single isolated image fixture, normal F3 viewer and exact module/HWND IDs.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$SalamanderExe,
    [ValidateSet('Bmp','Png','Jpeg','Gif','Tiff','Ico')]
    [string]$ImageFormat = 'Bmp',
    [switch]$UnicodeLongPath,
    # Explicit opt-in for a disposable first-run Windows profile only.
    [switch]$AllowFirstRunLanguageSelection,
    [ValidateRange(5, 120)][int]$TimeoutSeconds = 25
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'PictView-HostDiagnostics.ps1')
if (-not $IsWindows) { throw 'PictView GUI acceptance requires Windows.' }
if ([Threading.Thread]::CurrentThread.GetApartmentState() -ne 'STA') {
    throw 'Use PowerShell 7 in STA mode (pwsh -Sta).'
}
if (-not (Test-Path -LiteralPath $SalamanderExe -PathType Leaf)) {
    throw "Salamander executable is missing: $SalamanderExe"
}
if (@(Get-Process salamand -ErrorAction SilentlyContinue).Count -gt 0) {
    throw 'Close other Salamander instances first; test cannot reuse a running process.'
}
$SalamanderExe = [IO.Path]::GetFullPath($SalamanderExe)
$expectedPlugin = Join-Path (Split-Path -Parent $SalamanderExe) 'plugins\pictview\pictview.spl'
if (-not (Test-Path -LiteralPath $expectedPlugin -PathType Leaf)) {
    throw "Built PictView plug-in missing: $expectedPlugin"
}

Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Runtime.InteropServices;
using System.Text;

public static class PictViewHostWindows
{
    public sealed class Window
    {
        public IntPtr Handle;
        public string Title;
        public string ClassName;
    }

    public delegate bool WindowCallback(IntPtr hwnd, IntPtr arg);
    [DllImport("user32.dll", SetLastError = true)]
    public static extern bool EnumWindows(WindowCallback callback, IntPtr arg);
    [DllImport("user32.dll", SetLastError = true)]
    private static extern bool EnumChildWindows(IntPtr parent, WindowCallback callback, IntPtr arg);
    [DllImport("user32.dll", CharSet = CharSet.Unicode, EntryPoint = "GetWindowTextW")]
    private static extern int GetWindowText(IntPtr hwnd, StringBuilder value, int length);
    [DllImport("user32.dll", ExactSpelling = true, EntryPoint = "GetWindowTextLengthW")]
    private static extern int GetWindowTextLength(IntPtr hwnd);
    [DllImport("user32.dll", CharSet = CharSet.Unicode, EntryPoint = "GetClassNameW")]
    private static extern int GetClassName(IntPtr hwnd, StringBuilder value, int length);
    [DllImport("user32.dll")]
    public static extern uint GetWindowThreadProcessId(IntPtr hwnd, out uint processId);
    [DllImport("user32.dll")]
    public static extern bool IsWindow(IntPtr hwnd);
    [DllImport("user32.dll")]
    public static extern bool IsWindowVisible(IntPtr hwnd);

    // Main title can change after WaitForInputIdle returns.
    public static string GetWindowCaption(IntPtr hwnd)
    {
        int length = GetWindowTextLength(hwnd);
        if (length <= 0 || length > 65535)
            return String.Empty;
        var title = new StringBuilder(length + 1);
        GetWindowText(hwnd, title, title.Capacity);
        return title.ToString();
    }

    public static bool HasSingleFrameCaption(string caption, string path, int width, int height)
    {
        if (String.IsNullOrEmpty(caption) || String.IsNullOrEmpty(path) || width <= 0 || height <= 0)
            return false;
        // IDS_TITLE starts with the display path, followed by raster metadata.
        // The WIC viewer removes the extended path prefix for presentation.
        string prefix = String.Format(CultureInfo.InvariantCulture, "{0} ({1} x {2} x ",
                                      path, width, height);
        return caption.Length > prefix.Length && caption.StartsWith(prefix, StringComparison.Ordinal);
    }

    [DllImport("user32.dll")]
    public static extern bool SetForegroundWindow(IntPtr hwnd);
    [DllImport("user32.dll")]
    public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] private static extern bool ShowWindow(IntPtr window, int showCommand);
    [DllImport("user32.dll")] private static extern bool BringWindowToTop(IntPtr window);
    [DllImport("user32.dll", SetLastError = true)]
    private static extern bool AttachThreadInput(uint threadId, uint attachToId, bool attach);
    [DllImport("kernel32.dll")] private static extern uint GetCurrentThreadId();

    // Foreground activation is restricted by Windows even for a process we
    // just launched. Require the exact PID and live visible HWND at every
    // attempt. Only the bounded fallback shares the foreground input queue;
    // it must always detach, and the caller must recheck foreground before F3.
    public static bool TryActivateVerifiedWindow(IntPtr window, uint expectedPid, bool useSharedInputFallback)
    {
        if (window == IntPtr.Zero || expectedPid == 0 ||
            !IsWindow(window) || !IsWindowVisible(window))
            return false;

        uint ownerPid;
        if (GetWindowThreadProcessId(window, out ownerPid) == 0 || ownerPid != expectedPid)
            return false;
        if (GetForegroundWindow() == window)
            return true;

        ShowWindow(window, 9); // SW_RESTORE
        SetForegroundWindow(window);
        if (GetForegroundWindow() == window)
            return true;
        if (!useSharedInputFallback)
            return false;

        IntPtr previous = GetForegroundWindow();
        uint foregroundPid;
        uint foregroundThread = GetWindowThreadProcessId(previous, out foregroundPid);
        uint currentThread = GetCurrentThreadId();
        if (foregroundThread == 0 || foregroundThread == currentThread)
            return false;
        if (!AttachThreadInput(currentThread, foregroundThread, true))
            return false;

        try
        {
            // Never act if the user changed the foreground in the meantime,
            // or our test-owned window disappeared or changed its owner PID.
            uint latestOwner;
            if (GetForegroundWindow() != previous ||
                !IsWindow(window) ||
                GetWindowThreadProcessId(window, out latestOwner) == 0 ||
                latestOwner != expectedPid)
                return false;

            BringWindowToTop(window);
            SetForegroundWindow(window);
        }
        finally
        {
            AttachThreadInput(currentThread, foregroundThread, false);
        }
        return GetForegroundWindow() == window;
    }

    public static string GetForegroundOwnerSummary()
    {
        IntPtr window = GetForegroundWindow();
        uint pid;
        GetWindowThreadProcessId(window, out pid);
        var cls = new StringBuilder(256);
        if (window != IntPtr.Zero)
            GetClassName(window, cls, cls.Capacity);
        // Do not log another application's window title.
        return String.Format("HWND=0x{0:X}; PID={1}; class={2}",
                             window.ToInt64(), pid, cls.ToString());
    }

    [DllImport("user32.dll", EntryPoint = "PostMessageW", SetLastError = true)]
    public static extern bool PostMessage(IntPtr hwnd, uint msg, IntPtr w, IntPtr l);
    [DllImport("user32.dll")]
    private static extern int GetDlgCtrlID(IntPtr hwnd);
    [DllImport("user32.dll", SetLastError = true)]
    private static extern bool GetGUIThreadInfo(uint threadId, ref GuiThreadInfo info);
    [DllImport("user32.dll")]
    public static extern uint GetClipboardSequenceNumber();
    [DllImport("user32.dll", EntryPoint = "SendMessageTimeoutW", SetLastError = true)]
    public static extern IntPtr SendMessageTimeout(
        IntPtr hwnd, uint message, UIntPtr wParam, IntPtr lParam,
        uint flags, uint timeoutMilliseconds, out IntPtr result);

    [StructLayout(LayoutKind.Sequential)]
    private struct Rect
    {
        public int Left, Top, Right, Bottom;
    }

    [StructLayout(LayoutKind.Sequential)]
    private struct GuiThreadInfo
    {
        public uint cbSize;
        public uint flags;
        public IntPtr hwndActive, hwndFocus, hwndCapture, hwndMenuOwner;
        public IntPtr hwndMoveSize, hwndCaret;
        public Rect rcCaret;
    }

    public static bool IsFileListFocused(IntPtr mainWindow, uint expectedPid)
    {
        uint mainPid;
        uint threadId = GetWindowThreadProcessId(mainWindow, out mainPid);
        if (threadId == 0 || mainPid != expectedPid) return false;
        GuiThreadInfo info = new GuiThreadInfo();
        info.cbSize = (uint)Marshal.SizeOf(typeof(GuiThreadInfo));
        if (!GetGUIThreadInfo(threadId, ref info) || info.hwndFocus == IntPtr.Zero)
            return false;
        uint focusPid;
        GetWindowThreadProcessId(info.hwndFocus, out focusPid);
        return focusPid == expectedPid && GetDlgCtrlID(info.hwndFocus) == 950;
    }

    [DllImport("user32.dll")] private static extern IntPtr GetAncestor(IntPtr hwnd, uint flags);
    [DllImport("user32.dll")] private static extern bool IsHungAppWindow(IntPtr hwnd);
    [DllImport("user32.dll")] private static extern short GetAsyncKeyState(int virtualKey);
    [DllImport("kernel32.dll")] private static extern void SetLastError(uint error);

    private static string FocusClassName(IntPtr hwnd)
    {
        var name = new StringBuilder(128);
        return GetClassName(hwnd, name, name.Capacity) != 0 ? name.ToString() : String.Empty;
    }

    // WM_ACTIVATE deliberately preserves EditMode (mainwnd3.cpp). The
    // normal CEditLine VK_ESCAPE route returns focus to the active panel.
    // Only the empty, closed command line of the verified test HWND may
    // receive this single, synchronous, non-file-operation message.
    private static bool IsVerifiedCommandLineFocus(IntPtr main, uint pid, uint thread,
                                                   IntPtr combo, IntPtr edit)
    {
        uint mainPid, comboPid, editPid;
        GuiThreadInfo info = new GuiThreadInfo();
        info.cbSize = (uint)Marshal.SizeOf(typeof(GuiThreadInfo));
        return pid != 0 && thread != 0 && main != IntPtr.Zero &&
               combo != IntPtr.Zero && edit != IntPtr.Zero &&
               GetWindowThreadProcessId(main, out mainPid) == thread && mainPid == pid &&
               GetWindowThreadProcessId(combo, out comboPid) == thread && comboPid == pid &&
               GetWindowThreadProcessId(edit, out editPid) == thread && editPid == pid &&
               FocusClassName(main) == "SalamanderMainWindowVer25" &&
               GetForegroundWindow() == main && IsWindowVisible(main) &&
               IsWindowEnabled(main) && !IsHungAppWindow(main) &&
               GetDlgItem(main, 955) == combo && // IDC_EDITWINDOW, resource.rh2
               GetAncestor(combo, 1) == main && FocusClassName(combo) == "ComboBox" &&
               GetAncestor(edit, 1) == combo && FocusClassName(edit) == "Edit" &&
               IsWindowVisible(combo) && IsWindowEnabled(combo) &&
               IsWindowVisible(edit) && IsWindowEnabled(edit) &&
               GetGUIThreadInfo(thread, ref info) &&
               info.hwndActive == main && info.hwndFocus == edit &&
               info.hwndCapture == IntPtr.Zero && info.hwndMenuOwner == IntPtr.Zero &&
               (info.flags & 0x1E) == 0; // no menu or move/size loop
    }

    public static bool TryLeaveEmptyCommandLine(IntPtr main, uint pid)
    {
        uint owner;
        uint thread = GetWindowThreadProcessId(main, out owner);
        if (thread == 0 || owner != pid || pid == 0)
            return false;
        GuiThreadInfo info = new GuiThreadInfo();
        info.cbSize = (uint)Marshal.SizeOf(typeof(GuiThreadInfo));
        if (!GetGUIThreadInfo(thread, ref info))
            return false;
        IntPtr combo = GetDlgItem(main, 955);
        IntPtr edit = info.hwndFocus;
        if (!IsVerifiedCommandLineFocus(main, pid, thread, combo, edit))
            return false;

        IntPtr dropped, length;
        if (SendMessageTimeout(combo, 0x0157, UIntPtr.Zero, IntPtr.Zero,
                               2, 750, out dropped) == IntPtr.Zero ||
            SendMessageTimeout(edit, 0x000E, UIntPtr.Zero, IntPtr.Zero,
                               2, 750, out length) == IntPtr.Zero ||
            dropped != IntPtr.Zero || length != IntPtr.Zero)
            throw new InvalidOperationException(
                "Refusing command-line focus recovery: command history is open, text is nonempty or the read failed.");
        if (!IsVerifiedCommandLineFocus(main, pid, thread, combo, edit) ||
            (GetAsyncKeyState(0x10) & 0x8000) != 0 ||
            (GetAsyncKeyState(0x11) & 0x8000) != 0 ||
            (GetAsyncKeyState(0x12) & 0x8000) != 0)
            throw new InvalidOperationException("Command-line focus changed or a modifier is held; no Escape sent.");

        // CEditLine handles VK_ESCAPE in WM_KEYDOWN. Do not send global
        // input or a translated WM_CHAR; never repeat on ambiguous timeout.
        IntPtr ignored;
        SetLastError(0);
        if (SendMessageTimeout(edit, 0x0100, new UIntPtr(0x1B), new IntPtr(1),
                               2, 5000, out ignored) == IntPtr.Zero)
            throw new InvalidOperationException(
                "Verified command-line Escape dispatch failed: " + Marshal.GetLastWin32Error());
        return true;
    }

    public static string GetInputFocusSummary(IntPtr mainWindow, uint expectedPid)
    {
        uint mainPid;
        uint threadId = GetWindowThreadProcessId(mainWindow, out mainPid);
        if (threadId == 0 || mainPid != expectedPid)
            return "main HWND is not owned by the test process";
        GuiThreadInfo info = new GuiThreadInfo();
        info.cbSize = (uint)Marshal.SizeOf(typeof(GuiThreadInfo));
        if (!GetGUIThreadInfo(threadId, ref info))
            return "GetGUIThreadInfo failed";
        uint focusPid = 0;
        if (info.hwndFocus != IntPtr.Zero)
            GetWindowThreadProcessId(info.hwndFocus, out focusPid);
        return String.Format("thread={0}, focus=0x{1:X}, focusPid={2}, controlId={3}, active=0x{4:X}, focusClass={5}",
            threadId, info.hwndFocus.ToInt64(), focusPid,
            info.hwndFocus == IntPtr.Zero ? -1 : GetDlgCtrlID(info.hwndFocus),
            info.hwndActive.ToInt64(), FocusClassName(info.hwndFocus));
    }

    // Capture the actual text displayed in Salamander modal dialogs,
    // including their child Static controls. A title-only 'Error' is not
    // sufficient to distinguish a missing viewer association, startup error
    // or a decoder failure.
    public static string GetDialogDetails(uint processId)
    {
        var messages = new List<string>();
        foreach (var window in ForProcess(processId))
        {
            if (window.ClassName != "#32770" || !IsWindowVisible(window.Handle))
                continue;

            var parts = new List<string>();
            WindowCallback callback = (hwnd, unused) => {
                var title = new StringBuilder(4096);
                var cls = new StringBuilder(256);
                GetWindowText(hwnd, title, title.Capacity);
                GetClassName(hwnd, cls, cls.Capacity);
                var value = title.ToString().Trim();
                if (!String.IsNullOrEmpty(value))
                    parts.Add("[" + cls + "] " + value);
                return true;
            };
            // Win32 EnumChildWindows documents its BOOL return as unused.
            // Only the callback supplies observations; a zero return is not
            // evidence of failed enumeration. Empty/incomplete details still
            // fail the exact dialog classifiers and cannot authorize input.
            EnumChildWindows(window.Handle, callback, IntPtr.Zero);
            messages.Add("[" + window.Title + "] " + String.Join(" | ", parts));
        }
        return String.Join(" || ", messages);
    }

    [DllImport("user32.dll")]
    private static extern IntPtr GetDlgItem(IntPtr parent, int id);
    [DllImport("user32.dll")]
    private static extern bool IsWindowEnabled(IntPtr hwnd);

    // A visible dialog can be enumerated before WM_INITDIALOG has published
    // its caption/controls, or between two read-only snapshots as it closes.
    // This state permits another observation only, never any dialog input.
    public static bool IsUnpublishedStartupDialog(int dialogCount, string caption, string details)
    {
        // GetDialogDetails always appends a separator space after the
        // caption, even with no child text. The real empty snapshot is "[] ".
        // Accept precisely that representation as well as the existing
        // empty forms; do not strip or ignore any actual control text.
        return dialogCount == 1 && String.IsNullOrEmpty(caption) &&
            (String.IsNullOrEmpty(details) ||
             String.Equals(details, "[]", StringComparison.Ordinal) ||
             String.Equals(details, "[] ", StringComparison.Ordinal));
    }

    public static bool IsEnglishFirstRunLanguageDialog(string details)
    {
        return String.Equals(details,
            "[Open Salamander] [Static] Select one of the installed languages. | [Button] Get More &Languages... | [Button] &Refresh | [Button] About language version | [Static] Authors: | [Static] Web: | [Static] Comment: | [Static] English version | [Static] Help Directory: | [Static] ENGLISH | [Button] OK | [Button] &Exit",
            StringComparison.Ordinal);
    }

    // Never use a global Enter or acknowledge an arbitrary startup dialog.
    public static bool ConfirmEnglishFirstRunLanguageDialog(IntPtr dialog, uint expectedPid)
    {
        if (dialog == IntPtr.Zero || expectedPid == 0) return false;
        var dialogs = ForProcess(expectedPid).FindAll(w =>
            w.ClassName == "#32770" && IsWindowVisible(w.Handle));
        if (dialogs.Count != 1 || dialogs[0].Handle != dialog ||
            !IsEnglishFirstRunLanguageDialog(GetDialogDetails(expectedPid)))
            return false;
        uint ownerPid;
        if (!IsWindow(dialog) || !IsWindowEnabled(dialog) ||
            GetWindowThreadProcessId(dialog, out ownerPid) == 0 || ownerPid != expectedPid)
            return false;
        IntPtr ok = GetDlgItem(dialog, 1); // IDOK
        var cls = new StringBuilder(32);
        if (ok == IntPtr.Zero || !IsWindowVisible(ok) || !IsWindowEnabled(ok) ||
            GetWindowThreadProcessId(ok, out ownerPid) == 0 || ownerPid != expectedPid ||
            GetClassName(ok, cls, cls.Capacity) == 0 || cls.ToString() != "Button" ||
            GetDlgCtrlID(ok) != 1 || GetWindowCaption(ok) != "OK")
            return false;
        // The real dialog receives the normal IDOK/BN_CLICKED notification.
        return PostMessage(dialog, 0x0111, new IntPtr(1), ok);
    }

    public static bool IsCleanWelcomeDialog(string details)
    {
        return String.Equals(details,
            "[Welcome to Open Salamander 5.2 (x64)] [Static] &Import old configuration | [Static] &Remove old configurations | [Button] &Start | [Button] &Exit",
            StringComparison.Ordinal);
    }

    // src/dialogs2.cpp CImportConfigDialog::Transfer: the only combo item
    // is the default configuration, selection 0; no old keys => disabled
    // combo and empty deletion list. Never import or remove old configs.
    public static bool IsCleanWelcomeState(bool importEnabled, long count,
                                           long selection, long removalCount)
    {
        return !importEnabled && count == 1 && selection == 0 && removalCount == 0;
    }

    public static string DescribeWelcomeState(bool importEnabled, long count,
                                              long selection, long removalCount)
    {
        return String.Format("Welcome state: ImportEnabled={0}; ImportCount={1}; ImportSelection={2}; RemovalCount={3}",
            importEnabled, count, selection, removalCount);
    }

    private static bool IsOwnedControl(IntPtr hwnd, uint pid, int id, string name)
    {
        uint owner;
        var cls = new StringBuilder(64);
        return hwnd != IntPtr.Zero && IsWindow(hwnd) && IsWindowVisible(hwnd) &&
            GetWindowThreadProcessId(hwnd, out owner) != 0 && owner == pid &&
            GetDlgCtrlID(hwnd) == id && GetClassName(hwnd, cls, cls.Capacity) != 0 &&
            cls.ToString() == name;
    }

    private static long ReadControlInteger(IntPtr hwnd, uint msg)
    {
        IntPtr result;
        if (SendMessageTimeout(hwnd, msg, UIntPtr.Zero, IntPtr.Zero, 0x0002, 2000, out result)
            == IntPtr.Zero)
            throw new InvalidOperationException("Welcome control read timed out or failed.");
        return result.ToInt64();
    }

    public static bool ConfirmCleanWelcomeDialog(IntPtr dialog, uint expectedPid)
    {
        if (dialog == IntPtr.Zero || expectedPid == 0) return false;
        var dialogs = ForProcess(expectedPid).FindAll(w =>
            w.ClassName == "#32770" && IsWindowVisible(w.Handle));
        if (dialogs.Count != 1 || dialogs[0].Handle != dialog ||
            !IsCleanWelcomeDialog(GetDialogDetails(expectedPid)))
            return false;
        uint owner;
        if (!IsWindow(dialog) || !IsWindowEnabled(dialog) ||
            GetWindowThreadProcessId(dialog, out owner) == 0 || owner != expectedPid)
            return false;

        // src/lang/lang.rh and lang.rc: exact IDD_IMPORTCONFIG controls.
        IntPtr combo = GetDlgItem(dialog, 2461);
        IntPtr removal = GetDlgItem(dialog, 2463);
        IntPtr start = GetDlgItem(dialog, 1); // IDOK
        if (!IsOwnedControl(combo, expectedPid, 2461, "ComboBox") ||
            !IsOwnedControl(removal, expectedPid, 2463, "SysListView32") ||
            !IsOwnedControl(start, expectedPid, 1, "Button") ||
            !IsWindowEnabled(start) || GetWindowCaption(start) != "&Start")
            return false;

        // CB_GETCOUNT, CB_GETCURSEL and LVM_GETITEMCOUNT return scalar values.
        // No pointers into the other process; all reads have bounded timeouts.
        bool importEnabled = IsWindowEnabled(combo);
        long importCount = ReadControlInteger(combo, 0x0146);
        long importSelection = ReadControlInteger(combo, 0x0147);
        long removalCount = ReadControlInteger(removal, 0x1004);
        string state = DescribeWelcomeState(importEnabled, importCount, importSelection, removalCount);
        if (!IsCleanWelcomeState(importEnabled, importCount, importSelection, removalCount))
            throw new InvalidOperationException(
                "Refusing Welcome Start: old configurations or unexpected controls present. " +
                state + ". Use a disposable clean Windows profile.");
        Console.WriteLine(state);
        return PostMessage(dialog, 0x0111, new IntPtr(1), start);
    }

    // Always require the PID of our own freshly launched process.
    public static List<Window> ForProcess(uint processId)
    {
        var result = new List<Window>();
        WindowCallback callback = (hwnd, unused) => {
            uint pid;
            GetWindowThreadProcessId(hwnd, out pid);
            if (pid == processId)
            {
                var title = new StringBuilder(512);
                var cls = new StringBuilder(256);
                GetWindowText(hwnd, title, title.Capacity);
                GetClassName(hwnd, cls, cls.Capacity);
                result.Add(new Window {
                    Handle = hwnd, Title = title.ToString(), ClassName = cls.ToString()
                });
            }
            return true;
        };
        if (!EnumWindows(callback, IntPtr.Zero))
            throw new InvalidOperationException("Cannot enumerate Windows desktop.");
        return result;
    }
}
'@

function Wait-For {
    param([Parameter(Mandatory)][scriptblock]$Condition,
          [Parameter(Mandatory)][string]$Description)
    $deadline = [DateTime]::UtcNow.AddSeconds($TimeoutSeconds)
    do {
        if (& $Condition) { return }
        if ([DateTime]::UtcNow -ge $deadline) {
            throw "Timed out: $Description"
        }
        Start-Sleep -Milliseconds 100
    } while ($true)
}

function Focus-TestOwnedSalamander {
    param(
        [Parameter(Mandatory)][Diagnostics.Process]$TargetProcess,
        [Parameter(Mandatory)][IntPtr]$MainHandle,
        [Parameter(Mandatory)][int]$FocusTimeoutSeconds
    )

    $deadline = [DateTime]::UtcNow.AddSeconds($FocusTimeoutSeconds)
    $attempts = 0
    do {
        $TargetProcess.Refresh()
        if ($TargetProcess.HasExited) {
            throw 'Salamander exited before foreground activation.'
        }

        [uint32]$ownerPid = 0
        [void][PictViewHostWindows]::GetWindowThreadProcessId($MainHandle, [ref]$ownerPid)
        if ($ownerPid -ne [uint32]$TargetProcess.Id) {
            throw 'The intended Salamander main HWND no longer belongs to the test process.'
        }

        $dialog = [PictViewHostWindows]::GetDialogDetails([uint32]$TargetProcess.Id)
        if (-not [string]::IsNullOrEmpty($dialog)) {
            throw "Salamander showed a dialog before foreground activation: $dialog"
        }

        $attempts++
        # Match the existing long-path GUI driver's bounded activation
        # strategy. Most attempts do not join the foreground input queue.
        $useFallback = $attempts -eq 3 -or $attempts -eq 10
        if ([PictViewHostWindows]::TryActivateVerifiedWindow(
                $MainHandle, [uint32]$TargetProcess.Id, $useFallback) -and
            [PictViewHostWindows]::GetForegroundWindow() -eq $MainHandle) {
            return
        }
        Start-Sleep -Milliseconds 350
    } while ([DateTime]::UtcNow -lt $deadline)

    $foreground = [PictViewHostWindows]::GetForegroundOwnerSummary()
    throw ("Could not activate test-owned Salamander HWND after $attempts attempts. " +
           "Foreground: $foreground. Windows may deny SetForegroundWindow; no keys were sent.")
}

$root = Join-Path ([IO.Path]::GetTempPath()) ('pictview-host-' + [Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($root)
$extension = switch ($ImageFormat) {
    'Bmp'  { 'bmp' }
    'Png'  { 'png' }
    'Jpeg' { 'jpg' }
    'Gif'  { 'gif' }
    'Tiff' { 'tif' }
    'Ico'  { 'ico' }
}
$fixtureDirectory = $root
$fixtureName = 'test-image.' + $extension
if ($UnicodeLongPath) {
    if ($ImageFormat -ne 'Png') { throw 'UnicodeLongPath requires the PNG fixture.' }
    # Use ASCII parents to distinguish long-path support from ACP directory
    # loss, then a unique final directory and a non-ASCII image leaf.
    while ($fixtureDirectory.Length -lt 300) {
        $fixtureDirectory = Join-Path $fixtureDirectory ('p-' + ('a' * 64))
    }
    $fixtureDirectory = Join-Path $fixtureDirectory ('leaf-' + [Guid]::NewGuid().ToString('N'))
    $fixtureName = 'image-' + [char]0x6771 + [char]0x4eac + '-' +
        [char]::ConvertFromUtf32(0x1f600) + '.png'
}
$fixture = Join-Path $fixtureDirectory $fixtureName
$bitmapWidth = 2
$bitmapHeight = 1
$process = $null
$viewerHandle = [IntPtr]::Zero
try {
    if ($UnicodeLongPath) {
        if ($fixture.Length -le 260 -or $fixture.Length -ge 500) {
            throw "Unexpected UnicodeLongPath fixture length: $($fixture.Length)"
        }
        [void][IO.Directory]::CreateDirectory($fixtureDirectory)
        Write-Host "PictView UnicodeLongPath fixture: $($fixture.Length) UTF-16 units; $fixture"
    }
    # Arrange: exactly one disposable image with exact byte identity.
    # ICO has no GDI+ encoder; use a validated 1x1 32-bit DIB-in-ICO fixture.
    if ($ImageFormat -eq 'Ico') {
        $iconBytes = [Convert]::FromBase64String(
            'AAABAAEAAQEAAAEAIAAwAAAAFgAAACgAAAABAAAAAgAAAAEAIAAAAAAABAAAAAAAAAAAAAAAAAAAAAAAAAAAAP//AAAAAA==')
        [IO.File]::WriteAllBytes($fixture, $iconBytes)
    }
    else {
        $imageCodec = switch ($ImageFormat) {
            'Bmp'  { [Drawing.Imaging.ImageFormat]::Bmp }
            'Png'  { [Drawing.Imaging.ImageFormat]::Png }
            'Jpeg' { [Drawing.Imaging.ImageFormat]::Jpeg }
            'Gif'  { [Drawing.Imaging.ImageFormat]::Gif }
            'Tiff' { [Drawing.Imaging.ImageFormat]::Tiff }
        }
        $bitmap = [Drawing.Bitmap]::new($bitmapWidth, $bitmapHeight)
        try {
            $bitmap.SetPixel(0, 0, [Drawing.Color]::Red)
            $bitmap.SetPixel(1, 0, [Drawing.Color]::Lime)
            if ($UnicodeLongPath) {
                # GDI+ is only the fixture encoder; do not depend on its
                # filesystem path support when constructing a long-path test.
                $stream = [IO.MemoryStream]::new()
                try {
                    $bitmap.Save($stream, $imageCodec)
                    [IO.File]::WriteAllBytes($fixture, $stream.ToArray())
                }
                finally { $stream.Dispose() }
            }
            else {
                $bitmap.Save($fixture, $imageCodec)
            }
        }
        finally {
            $bitmap.Dispose()
        }
    }
    $expectedHash = [Convert]::ToHexString(
        [Security.Cryptography.SHA256]::HashData([IO.File]::ReadAllBytes($fixture)))
    # Override both saved panel paths, following Test-SalamanderGui-LongPaths.ps1.
    $startupArgs = '-l "{0}" -r "{0}" -p 2' -f $fixtureDirectory
    # Isolate the child's cache so stale SAL*.tmp directories in the user's
    # real TEMP cannot trigger a destructive cleanup question during F3.
    $processTemp = Join-Path $root 'process-temp'
    if ($processTemp.Length -ge 240) {
        throw 'PictView host TEMP path is too long for native disk-cache paths.'
    }
    [void][IO.Directory]::CreateDirectory($processTemp)
    $process = Start-Process -FilePath $SalamanderExe -ArgumentList $startupArgs `
        -WorkingDirectory (Split-Path -Parent $SalamanderExe) `
        -Environment @{ TEMP = $processTemp; TMP = $processTemp } -PassThru

    # Act: open the exact selected image via Salamander's normal F3.
    # Do not modify viewer associations. The long-path variant uses a native
    # clipboard snapshot to verify the active panel, then restores it before F3.
    $fixtures = @(Get-ChildItem -LiteralPath $fixtureDirectory -File)
    if ($fixtures.Count -ne 1 -or $fixtures[0].FullName -cne $fixture) {
        throw "Expected exactly one isolated $ImageFormat image fixture."
    }
    $firstRun = @{ Language = $false; Welcome = $false; Pending = [IntPtr]::Zero; UnpublishedObserved = $false }
    Wait-For -Description 'test Salamander main HWND' -Condition {
        $process.Refresh()
        if ($process.HasExited) { throw 'Salamander exited before GUI readiness.' }
        $windows = @([PictViewHostWindows]::ForProcess([uint32]$process.Id))
        $dialogs = @($windows | Where-Object {
            $_.ClassName -ceq '#32770' -and [PictViewHostWindows]::IsWindowVisible($_.Handle)
        })
        if ($firstRun.Pending -ne [IntPtr]::Zero) {
            if ([PictViewHostWindows]::IsWindow($firstRun.Pending)) {
                if ($dialogs.Count -gt 1 -or
                    ($dialogs.Count -eq 1 -and $dialogs[0].Handle -ne $firstRun.Pending)) {
                    throw 'Unexpected overlapping startup dialogs; no further confirmation sent.'
                }
                return $false
            }
            $firstRun.Pending = [IntPtr]::Zero
        }
        if ($dialogs.Count -gt 0) {
            $details = [PictViewHostWindows]::GetDialogDetails([uint32]$process.Id)
            if ($dialogs.Count -eq 1 -and [PictViewHostWindows]::IsUnpublishedStartupDialog(
                    $dialogs.Count, $dialogs[0].Title, $details)) {
                if (-not $firstRun.UnpublishedObserved) {
                    Write-Warning ("Startup dialog has not published caption/controls: HWND=0x{0:X}; PID={1}. Observing only, within the existing startup deadline." -f
                        $dialogs[0].Handle.ToInt64(), $process.Id)
                    $firstRun.UnpublishedObserved = $true
                }
                return $false
            }
            if (-not $AllowFirstRunLanguageSelection -or $dialogs.Count -ne 1) {
                throw "Unexpected modal dialog before F3: $details"
            }
            if (-not $firstRun.Language -and -not $firstRun.Welcome -and
                [PictViewHostWindows]::IsEnglishFirstRunLanguageDialog($details)) {
                if (-not [PictViewHostWindows]::ConfirmEnglishFirstRunLanguageDialog(
                        $dialogs[0].Handle, [uint32]$process.Id)) {
                    throw 'Refusing unverified first-run language dialog or IDOK control.'
                }
                $firstRun.Language = $true
                Write-Host 'Verified English language dialog: IDOK sent once.'
            }
            elseif (-not $firstRun.Welcome -and
                [PictViewHostWindows]::IsCleanWelcomeDialog($details)) {
                if (-not [PictViewHostWindows]::ConfirmCleanWelcomeDialog(
                        $dialogs[0].Handle, [uint32]$process.Id)) {
                    throw 'Refusing unverified Welcome dialog or Start control.'
                }
                $firstRun.Welcome = $true
                Write-Host 'Verified Welcome dialog: default configuration only, no old configurations; Start sent once.'
            }
            else {
                throw "Unexpected modal dialog before F3: $details"
            }
            $firstRun.Pending = $dialogs[0].Handle
            return $false
        }
        return @($windows | Where-Object {
            $_.ClassName -ceq 'SalamanderMainWindowVer25' -and
            $_.Title -match 'Open Salamander' -and
            [PictViewHostWindows]::IsWindowVisible($_.Handle)
        }).Count -eq 1
    }
    if ($firstRun.Language) {
        Write-Host 'PASS: verified English first-run language dialog closed; real main window appeared.'
    }
    if ($firstRun.Welcome) {
        Write-Host 'PASS: verified Welcome dialog closed without importing or deleting old configurations; real main window appeared.'
    }
    if (-not $process.WaitForInputIdle(15000)) {
        throw 'Salamander did not reach input-idle before GUI interaction.'
    }
    $main = @([PictViewHostWindows]::ForProcess([uint32]$process.Id) |
              Where-Object { $_.ClassName -ceq 'SalamanderMainWindowVer25' -and
                             $_.Title -match 'Open Salamander' -and
                             [PictViewHostWindows]::IsWindowVisible($_.Handle) })[0]
    # WaitForInputIdle is not sufficient: LoadConfig and command-line
    # panel navigation are completed after the main HWND appears.
    # Observe the live title rather than a one-time Window.Title snapshot.
    $expectedDirectoryName = Split-Path -Leaf $fixtureDirectory
    $pathObservation = @{ Title = '<not observed>'; PathLength = -1; ClipboardTouched = $false }
    $pathSnapshot = $null
    try {
        if ($UnicodeLongPath) {
            Add-Type -Path (Join-Path $PSScriptRoot 'Clipboard-Snapshot.cs')
            $pathSnapshot = [SalamanderClipboardSnapshot]::Capture()
        }
        Wait-For -Description 'Salamander command-line panel paths applied' -Condition {
            $process.Refresh()
            if ($process.HasExited -or
                -not [PictViewHostWindows]::IsWindow($main.Handle)) {
                throw 'Salamander exited before the test directory was selected.'
            }
            $startupDialog = [PictViewHostWindows]::GetDialogDetails([uint32]$process.Id)
            if (-not [string]::IsNullOrEmpty($startupDialog)) {
                throw "Salamander displayed a modal dialog before F3: $startupDialog"
            }
            $pathObservation.Title = [PictViewHostWindows]::GetWindowCaption($main.Handle)
            if ($UnicodeLongPath) {
                # SetWindowTitle deliberately uses MAINWINDOW_NAME for a long
                # disk panel; the title cannot prove the current directory.
                # Read the full active-panel path using the existing command.
                [uint32]$ownerPid = 0
                [void][PictViewHostWindows]::GetWindowThreadProcessId($main.Handle, [ref]$ownerPid)
                if ($ownerPid -ne [uint32]$process.Id -or
                    $main.ClassName -cne 'SalamanderMainWindowVer25') {
                    throw 'Refusing panel-path command for an unverified main HWND.'
                }
                $before = [PictViewHostWindows]::GetClipboardSequenceNumber()
                if ($before -eq 0) { throw 'Clipboard sequence unavailable before panel-path command.' }
                [IntPtr]$commandResult = [IntPtr]::Zero
                $pathObservation.ClipboardTouched = $true
                $sent = [PictViewHostWindows]::SendMessageTimeout(
                    $main.Handle, [uint32]0x0111, [UIntPtr]::new([uint32]711),
                    [IntPtr]::Zero, [uint32]0x0002, [uint32]5000,
                    [ref]$commandResult)
                $commandError = [Runtime.InteropServices.Marshal]::GetLastWin32Error()
                if ($sent -eq [IntPtr]::Zero) {
                    throw "CopyCurrentPathToClipboard failed: Win32 error $commandError."
                }
                $published = [PictViewHostWindows]::GetClipboardSequenceNumber()
                if ($published -eq 0 -or $published -eq $before) { return $false }
                try {
                    $observed = [Windows.Forms.Clipboard]::GetText(
                        [Windows.Forms.TextDataFormat]::UnicodeText)
                }
                catch { return $false } # retry only the read-only path command
                if ([PictViewHostWindows]::GetClipboardSequenceNumber() -ne $published) {
                    return $false
                }
                $observed = $observed.TrimEnd([char]13, [char]10)
                $pathObservation.PathLength = $observed.Length
                return [string]::Equals($observed, $fixtureDirectory,
                                        [StringComparison]::Ordinal)
            }
            return $pathObservation.Title.Contains($expectedDirectoryName,
                                            [StringComparison]::OrdinalIgnoreCase)
        }
    }
    catch {
        throw ("Salamander did not apply -l/-r to the test-owned panels. " +
               "Expected directory '$fixtureDirectory'; last main title '$($pathObservation.Title)'. " +
               "Last observed panel path length: $($pathObservation.PathLength). " +
               "Viewer not invoked. $($_.Exception.Message)")
    }
    finally {
        if ($null -ne $pathSnapshot) {
            try {
                if ($pathObservation.ClipboardTouched) {
                    for ($attempt = 1; $attempt -le 3; $attempt++) {
                        try {
                            $pathSnapshot.Restore()
                            Write-Host 'PASS: Native clipboard snapshot restored'
                            break
                        }
                        catch { if ($attempt -eq 3) { throw } }
                    }
                }
            }
            finally { $pathSnapshot.Dispose() }
        }
    }
    if ($UnicodeLongPath) {
        Write-Host "PASS: exact active panel path verified ($($fixtureDirectory.Length) UTF-16 units)"
    }
    Focus-TestOwnedSalamander -TargetProcess $process -MainHandle $main.Handle -FocusTimeoutSeconds $TimeoutSeconds

    # Do not guess where End/F3 will be delivered. The main HWND may be
    # foreground while its command line or a toolbar child has input focus.
    # IDC_FILES = 950 (src/resource.rh2), the same invariant used by the
    # established Salamander long-path GUI test.
    $testIsAdmin = [Security.Principal.WindowsPrincipal]::new(
        [Security.Principal.WindowsIdentity]::GetCurrent()
    ).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
    if (-not $testIsAdmin -and $main.Title -match '\(Administrator\)') {
        throw ('Test Salamander is elevated but the GUI-test PowerShell is not. ' +
               'Windows UIPI can block SendKeys. Run both at the same integrity level.')
    }

    if (-not [PictViewHostWindows]::IsFileListFocused(
            $main.Handle, [uint32]$process.Id)) {
        # WM_ACTIVATE preserves EditMode in mainwnd3.cpp. Restore the actual
        # input precondition; do not assume that a foreground main HWND
        # implies file-list focus.
        $focusBefore = [PictViewHostWindows]::GetInputFocusSummary(
            $main.Handle, [uint32]$process.Id)
        Write-Host "PictView focus before recovery: $focusBefore"
        if ([PictViewHostWindows]::GetForegroundWindow() -ne $main.Handle -or
            -not [string]::IsNullOrEmpty([PictViewHostWindows]::GetDialogDetails([uint32]$process.Id))) {
            throw 'Cannot restore PictView file-list focus: main window not foreground or modal dialog present.'
        }
        # This notification is sent only to the verified test-owned main HWND.
        [IntPtr]$activationResult = [IntPtr]::Zero
        $activated = [PictViewHostWindows]::SendMessageTimeout(
            $main.Handle, [uint32]0x0006, [UIntPtr]::new([uint32]1),
            [IntPtr]::Zero, [uint32]0x0002, [uint32]5000,
            [ref]$activationResult)
        if ($activated -eq [IntPtr]::Zero) {
            throw 'Salamander WM_ACTIVATE failed to restore file-list focus; no keys sent.'
        }
    }
    if (-not [PictViewHostWindows]::IsFileListFocused(
            $main.Handle, [uint32]$process.Id) -and
        [string]::IsNullOrEmpty([PictViewHostWindows]::GetDialogDetails([uint32]$process.Id))) {
        if ([PictViewHostWindows]::TryLeaveEmptyCommandLine($main.Handle, [uint32]$process.Id)) {
            Write-Host 'PictView focus recovery: one targeted Escape to verified empty command line.'
        }
    }
    if ([PictViewHostWindows]::GetForegroundWindow() -ne $main.Handle -or
        -not [PictViewHostWindows]::IsFileListFocused(
            $main.Handle, [uint32]$process.Id) -or
        -not [string]::IsNullOrEmpty([PictViewHostWindows]::GetDialogDetails([uint32]$process.Id))) {
        $focus = [PictViewHostWindows]::GetInputFocusSummary(
            $main.Handle, [uint32]$process.Id)
        throw "No verified file-list focus before sending F3: $focus. No keys sent."
    }
    if (-not $UnicodeLongPath -and
        -not [PictViewHostWindows]::GetWindowCaption($main.Handle).Contains(
            $expectedDirectoryName, [StringComparison]::OrdinalIgnoreCase)) {
        throw 'Test panel directory changed during focus recovery. No file-operation keys sent.'
    }

    [Windows.Forms.SendKeys]::SendWait('{END}')
    if ([PictViewHostWindows]::GetForegroundWindow() -ne $main.Handle -or
        -not [PictViewHostWindows]::IsFileListFocused(
            $main.Handle, [uint32]$process.Id)) {
        $focus = [PictViewHostWindows]::GetInputFocusSummary(
            $main.Handle, [uint32]$process.Id)
        throw "Focus changed before sending F3: $focus. No viewer command sent."
    }
    [Windows.Forms.SendKeys]::SendWait('{F3}')
    try {
        Wait-For -Description 'WIC PictView HWND owned by test Salamander' -Condition {
        $dialog = [PictViewHostWindows]::GetDialogDetails([uint32]$process.Id)
        if (-not [string]::IsNullOrEmpty($dialog)) {
            throw "Error dialog after F3: $dialog"
        }
        $windows = [PictViewHostWindows]::ForProcess([uint32]$process.Id)
        # This is the actual Win32 class in src/viewer.cpp, not an
        # inferred caption. Once F3 opens it, WIC will not appear later.
        if (@($windows | Where-Object {
                $_.ClassName -ceq "Salamander's Viewer Window"
            }).Count -gt 0) {
            throw 'F3 opened the internal viewer instead of PictView.'
        }
        $found = @($windows | Where-Object {
            $_.ClassName -ceq 'OpenSalamander.PictView.WIC'
        })
        if ($found.Count -gt 1) {
            throw 'Multiple WIC viewer windows unexpectedly opened.'
        }
        if ($found.Count -eq 1) {
            $script:viewerHandle = $found[0].Handle
            return $true
        }
        $process.Refresh()
        if ($process.HasExited) {
            throw 'Salamander exited after F3 without opening the WIC viewer.'
        }
        return $false
        }
    }
    catch {
        $ownedWindows = @([PictViewHostWindows]::ForProcess([uint32]$process.Id))
        $windows = @($ownedWindows | ForEach-Object { "[$($_.ClassName)] $($_.Title)" })
        $internalViewer = @($ownedWindows | Where-Object {
            $_.ClassName -ceq "Salamander's Viewer Window"
        }).Count -gt 0
        $actualViewerClass = if ($internalViewer) { "Salamander's Viewer Window" } else { '' }
        $loaded = @($process.Modules | Where-Object {
            $_.FileName -ieq $expectedPlugin
        }).Count -gt 0
        $dialog = [PictViewHostWindows]::GetDialogDetails([uint32]$process.Id)
        $hint = Get-PictViewHostFailureHint -DialogText $dialog -PictViewResident $loaded -ActualViewerClass $actualViewerClass
        throw ("PictView host smoke failed: $hint " +
               "Dialog: '$dialog'. Test-owned windows: $($windows -join '; '). " +
               "Original failure: $($_.Exception.Message)")
    }

    # Assert: the real SPL was loaded, window identity matches, and the file
    # was not modified. Close the viewer without modifying the source.
    $process.Refresh()
    $plugins = @($process.Modules | Where-Object {
        $_.FileName -ieq $expectedPlugin
    })
    if ($plugins.Count -ne 1) {
        throw "WIC viewer exists but expected SPL module is not loaded: $expectedPlugin"
    }
    if ($UnicodeLongPath) {
        # The original IDS_TITLE includes image metadata after the full
        # display path. Keep ordinal equality on its complete path field.
        $actualTitle = [PictViewHostWindows]::GetWindowCaption($viewerHandle)
        if (-not [PictViewHostWindows]::HasSingleFrameCaption(
                $actualTitle, $fixture, $bitmapWidth, $bitmapHeight)) {
            if ([PictViewHostWindows]::HasSingleFrameCaption(
                    $actualTitle, $fixtureName, $bitmapWidth, $bitmapHeight)) {
                throw 'The PictView ShowPathInTitle option must be enabled to verify the exact long UTF-16 path.'
            }
            throw "Unexpected WIC viewer caption. Expected the exact UTF-16 path '$fixture' and ${bitmapWidth}x${bitmapHeight} pixels; actual '$actualTitle'."
        }
    }
    $actualHash = [Convert]::ToHexString(
        [Security.Cryptography.SHA256]::HashData([IO.File]::ReadAllBytes($fixture)))
    if ($actualHash -cne $expectedHash) {
        throw "Viewing changed the disposable $ImageFormat fixture bytes."
    }
    if (-not [PictViewHostWindows]::PostMessage($viewerHandle, 0x0010,
                                                [IntPtr]::Zero, [IntPtr]::Zero)) {
        throw 'Could not close the WIC viewer HWND.'
    }
    Wait-For -Description 'WIC PictView HWND close' -Condition {
        return -not [PictViewHostWindows]::IsWindow($viewerHandle)
    }
    if ($UnicodeLongPath) {
        Write-Host 'PASS: PictView F3 exact Unicode long path and unchanged image bytes.'
    }
    Write-Host "PASS: $ImageFormat F3: owned Salamander PID $($process.Id) loaded PictView SPL, opened/closed WIC viewer without changing the image."
    if ($AllowFirstRunLanguageSelection) {
        # Save the normal startup configuration on the disposable VM. Do not
        # bypass unknown exit dialogs or silently count a forced kill as success.
        [uint32]$closingPid = 0
        if ([PictViewHostWindows]::GetWindowThreadProcessId($main.Handle, [ref]$closingPid) -eq 0 -or
            $closingPid -ne [uint32]$process.Id -or
            -not [PictViewHostWindows]::PostMessage($main.Handle, 0x0010, [IntPtr]::Zero, [IntPtr]::Zero)) {
            throw 'Could not close the verified test main window.'
        }
        Wait-For -Description 'normal first-run test process shutdown' -Condition {
            $process.Refresh()
            if ($process.HasExited) { return $true }
            $dialog = [PictViewHostWindows]::GetDialogDetails([uint32]$process.Id)
            if ($dialog) { throw "Unexpected modal dialog on normal shutdown: $dialog" }
            return $false
        }
        if ($process.ExitCode -ne 0) { throw "Normal shutdown failed: $($process.ExitCode)" }
        Write-Host 'PASS: disposable first-run test process closed normally.'
    }
}
catch {
    if ($process -and -not $process.HasExited) {
        $summary = @([PictViewHostWindows]::ForProcess([uint32]$process.Id) |
                     ForEach-Object { "[$($_.ClassName)] $($_.Title)" })
        Write-Warning ("Test process windows: " + ($summary -join '; '))
    }
    throw
}
finally {
    if ($process) {
        $process.Refresh()
        if (-not $process.HasExited) {
            # Terminate only the child we launched, never an existing instance.
            Stop-Process -Id $process.Id -Force -ErrorAction SilentlyContinue
        }
        $process.Dispose()
    }
    if (Test-Path -LiteralPath $root -PathType Container) {
        Remove-Item -LiteralPath $root -Recurse -Force
    }
}

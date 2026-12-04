# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$SalamanderExe,
    [ValidateSet('Archive','Cancel','Occupied','MissingOriginal')][string]$Case = 'Archive'
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (-not [Environment]::UserInteractive) { throw 'Interactive Windows desktop required.' }
$exe = (Resolve-Path -LiteralPath $SalamanderExe).ProviderPath
Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;
using Microsoft.Win32.SafeHandles;

public static class RecoveryArchiveGuiProbe {
    [StructLayout(LayoutKind.Sequential)]
    struct Info {
        public uint Attributes;
        public System.Runtime.InteropServices.ComTypes.FILETIME Creation, Access, Write;
        public uint Volume, SizeHigh, SizeLow, Links, IndexHigh, IndexLow;
    }
    [DllImport("kernel32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    static extern SafeFileHandle CreateFileW(string path, uint access, uint share,
        IntPtr security, uint creation, uint flags, IntPtr template);
    [DllImport("kernel32.dll", SetLastError=true)]
    static extern bool GetFileInformationByHandle(SafeFileHandle h, out Info i);
    public static string Identity(string path) {
        using (var h = CreateFileW(path, 0x80, 1, IntPtr.Zero, 3, 0x200000, IntPtr.Zero)) {
            Info i;
            if (h.IsInvalid || !GetFileInformationByHandle(h, out i) ||
                (i.Attributes & 0x410) != 0 || i.Links != 1 || (i.IndexHigh == 0 && i.IndexLow == 0))
                throw new InvalidOperationException("Cannot verify fixture identity: " + path);
            return FormattableString.Invariant($"{i.Volume}:{i.IndexHigh}:{i.IndexLow}");
        }
    }
    delegate bool EnumProc(IntPtr h, IntPtr p);
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc cb, IntPtr p);
    [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr parent, EnumProc cb, IntPtr p);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] public static extern bool IsWindowEnabled(IntPtr h);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)]
    static extern int GetWindowTextW(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)]
    static extern int GetClassNameW(IntPtr h, StringBuilder s, int n);
    [DllImport("user32.dll")] public static extern IntPtr GetDlgItem(IntPtr h, int id);
    [DllImport("user32.dll")] static extern int GetDlgCtrlID(IntPtr h);
    [DllImport("user32.dll", EntryPoint="SendMessageTimeoutW", SetLastError=true)]
    static extern IntPtr SendValue(IntPtr h, uint msg, UIntPtr w, IntPtr l,
        uint flags, uint timeout, out UIntPtr result);
    [DllImport("user32.dll", EntryPoint="SendMessageTimeoutW", CharSet=CharSet.Unicode, SetLastError=true)]
    static extern IntPtr SendText(IntPtr h, uint msg, UIntPtr w, StringBuilder l,
        uint flags, uint timeout, out UIntPtr result);
    [DllImport("user32.dll", CharSet=CharSet.Unicode, SetLastError=true)]
    static extern bool PostMessageW(IntPtr h, uint msg, IntPtr w, IntPtr l);
    public static string ClassName(IntPtr h) {
        var b = new StringBuilder(128); GetClassNameW(h, b, b.Capacity); return b.ToString();
    }
    public static IntPtr[] Dialogs(int pid) {
        var list = new List<IntPtr>();
        EnumWindows((h,p) => {
            uint actual; GetWindowThreadProcessId(h, out actual);
            if (actual == (uint)pid && IsWindowVisible(h) && ClassName(h) == "#32770") {
                var title = new StringBuilder(256); GetWindowTextW(h, title, title.Capacity);
                if (title.ToString() == "Open Salamander - Archive recovery") list.Add(h);
            }
            return true;
        }, IntPtr.Zero);
        return list.ToArray();
    }
    public static string Text(IntPtr h) {
        UIntPtr result;
        if (h == IntPtr.Zero || SendValue(h, 0xE, UIntPtr.Zero, IntPtr.Zero, 2, 2000, out result) == IntPtr.Zero)
            throw new InvalidOperationException("WM_GETTEXTLENGTH failed");
        ulong n = result.ToUInt64();
        if (n > 200000) throw new InvalidOperationException("Unexpected control text length");
        var b = new StringBuilder((int)n + 1);
        if (SendText(h, 0xD, (UIntPtr)(n + 1), b, 2, 2000, out result) == IntPtr.Zero ||
            result.ToUInt64() != n)
            throw new InvalidOperationException("WM_GETTEXT failed or text changed");
        return b.ToString();
    }
    public static IntPtr[] VisibleChildren(IntPtr parent, string kind) {
        var list = new List<IntPtr>();
        EnumChildWindows(parent, (h,p) => {
            if (IsWindowVisible(h) && ClassName(h) == kind) list.Add(h);
            return true;
        }, IntPtr.Zero);
        return list.ToArray();
    }
    public static int SoleOkId(IntPtr dialog) {
        var buttons = VisibleChildren(dialog, "Button");
        if (buttons.Length != 1 || !IsWindowEnabled(buttons[0])) return 0;
        int id = GetDlgCtrlID(buttons[0]);
        return (id == 1 || id == 2) && Text(buttons[0]) == "OK" ? id : 0;
    }
    public static string StatusText(IntPtr dialog, string expected) {
        int matches = 0;
        foreach (var child in VisibleChildren(dialog, "Static"))
            if (Text(child) == expected) ++matches;
        if (matches != 1) throw new InvalidOperationException("Exact status text not found");
        return expected;
    }
    public static void CheckDefaultCancel(IntPtr h) {
        UIntPtr result;
        if (SendValue(h, 0x400, UIntPtr.Zero, IntPtr.Zero, 2, 2000, out result) == IntPtr.Zero ||
            result.ToUInt64() != 0x534B0002)
            throw new InvalidOperationException("Cancel is not the default dialog action");
    }
    public static void Click(IntPtr dialog, int pid, int id, string label) {
        uint actual; GetWindowThreadProcessId(dialog, out actual);
        IntPtr button = GetDlgItem(dialog, id);
        uint child; GetWindowThreadProcessId(button, out child);
        if (actual != (uint)pid || child != (uint)pid || GetDlgCtrlID(button) != id ||
            ClassName(button) != "Button" || !IsWindowVisible(button) || !IsWindowEnabled(button) ||
            Text(button) != label || !PostMessageW(dialog, 0x111, (IntPtr)id, button))
            throw new InvalidOperationException("Cannot acknowledge exact owned dialog button");
    }
}
'@

function Assert-True([bool]$Condition, [string]$Message) {
    if (-not $Condition) { throw $Message }
    Write-Host "PASS: $Message"
}
function Get-Evidence([string]$Path) {
    $id = [RecoveryArchiveGuiProbe]::Identity($Path)
    $hash = [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([IO.File]::ReadAllBytes($Path)))
    return "$id|$hash"
}
function Get-Inventory([string]$Directory) {
    $entries = [Collections.Generic.Dictionary[string,string]]::new([StringComparer]::Ordinal)
    foreach ($path in [IO.Directory]::EnumerateFileSystemEntries($Directory)) {
        $entries.Add([IO.Path]::GetFileName($path), (Get-Evidence $path))
    }
    return ,$entries
}
function Assert-Inventory($Expected, $Actual) {
    Assert-True ($Expected.Count -eq $Actual.Count) 'Exact recovery entry count'
    foreach ($name in $Expected.Keys) {
        Assert-True ($Actual.ContainsKey($name) -and $Actual[$name] -ceq $Expected[$name]) "Exact identity and bytes: $name"
    }
}
function Wait-Dialog($Process, [bool]$Confirmation) {
    $watch = [Diagnostics.Stopwatch]::StartNew()
    while ($watch.Elapsed.TotalSeconds -lt 15) {
        if ($Process.HasExited) { throw "Recovery process exited early: $($Process.ExitCode)" }
        $dialogs = @([RecoveryArchiveGuiProbe]::Dialogs($Process.Id))
        if ($dialogs.Count -gt 1) { throw 'Ambiguous recovery dialogs' }
        if ($dialogs.Count -eq 1) {
            $dialog = $dialogs[0]
            $edit = [RecoveryArchiveGuiProbe]::GetDlgItem($dialog, 1001)
            if ($Confirmation -and $edit -ne [IntPtr]::Zero -and
                [RecoveryArchiveGuiProbe]::IsWindowVisible($edit) -and
                [RecoveryArchiveGuiProbe]::Text($edit).Length -gt 0) { return $dialog }
            if (-not $Confirmation -and $edit -eq [IntPtr]::Zero) {
                if ([RecoveryArchiveGuiProbe]::SoleOkId($dialog) -ne 0) { return $dialog }
            }
        }
        Start-Sleep -Milliseconds 50
    }
    throw 'Timed out waiting for exact recovery dialog'
}

$root = Join-Path ([IO.Path]::GetTempPath()) ('OpenSal-RecoveryArchiveGui-' + [Guid]::NewGuid().ToString('N'))
$parent = $root
$process = $null
$passed = $false
try {
    for ($i=0; $i -lt 5; $i++) {
        $parent = Join-Path $parent ("level-$i-中文🚀-" + ('x' * 80))
    }
    [void][IO.Directory]::CreateDirectory($parent)
    Assert-True ($parent.Length -gt 260 -and $parent -match '^[A-Za-z]:\\') 'Local Unicode fixture exceeds MAX_PATH'
    $parent = '\\?\' + $parent
    $targetName = 'original-中文🚀.txt'
    $stageName = '.opensal-7z-12345678-0000000000000001-0000000000000002.tmp'
    $backupName = $stageName + '.previous'
    $recordName = $stageName + '.record'
    $target = [IO.Path]::Combine($parent,$targetName)
    $stage = [IO.Path]::Combine($parent,$stageName)
    $backup = [IO.Path]::Combine($parent,$backupName)
    $record = [IO.Path]::Combine($parent,$recordName)
    $archivedName = $recordName + '.resolved'
    $archived = [IO.Path]::Combine($parent,$archivedName)
    [IO.File]::WriteAllBytes($target,[Text.Encoding]::UTF8.GetBytes('original bytes'))
    [IO.File]::WriteAllBytes($stage,[Text.Encoding]::UTF8.GetBytes('staging bytes'))
    [IO.File]::WriteAllBytes([IO.Path]::Combine($parent,'guard.txt'),[Text.Encoding]::UTF8.GetBytes('unrelated guard'))
    $oldId = [RecoveryArchiveGuiProbe]::Identity($target)
    $newId = [RecoveryArchiveGuiProbe]::Identity($stage)
    $original = Get-Evidence $target
    Assert-True ($oldId -cne $newId) 'Independent original and staging identities differ'
    $lines = @(
        'Open Salamander archive recovery record v1'
        'Intent only; not a commit marker. Do not overwrite or delete by name alone.'
        "Target: $target"
        "Staging: $stage"
        "Original recovery: $backup"
        "Original identity (volume:index-high:index-low): $oldId"
        "Staging identity (volume:index-high:index-low): $newId"
    )
    $description = [string]::Join([string][char]13+[char]10,$lines) + [char]13 + [char]10
    [IO.File]::WriteAllText($record,$description,[Text.UnicodeEncoding]::new($false,$true,$true))
    if ($Case -eq 'MissingOriginal') {
        [IO.File]::Move($target,$backup)
    }
    if ($Case -eq 'Occupied') {
        [IO.File]::WriteAllBytes($archived,[Text.Encoding]::UTF8.GetBytes('foreign archived record'))
    }
    $expected = Get-Inventory $parent
    $recordEvidence = $expected[$recordName]
    if ($Case -eq 'MissingOriginal') {
        Assert-True ($expected[$backupName] -ceq $original) 'Interrupted original retained at backup'
    } else {
        Assert-True ($expected[$targetName] -ceq $original) 'Original identity and bytes at restored target'
    }
    $start = [Diagnostics.ProcessStartInfo]::new($exe)
    $start.UseShellExecute = $false
    $start.ArgumentList.Add('--archive-resolved-recovery')
    $start.ArgumentList.Add($target)
    $start.ArgumentList.Add($record)
    $start.ArgumentList.Add($archived)
    $process = [Diagnostics.Process]::Start($start)
    if ($Case -in 'Archive','Cancel') {
        $dialog = Wait-Dialog $process $true
        $edit = [RecoveryArchiveGuiProbe]::GetDlgItem($dialog,1001)
        Assert-True ([RecoveryArchiveGuiProbe]::ClassName($edit) -ceq 'Edit') 'Exact recovery details control'
        $details = [RecoveryArchiveGuiProbe]::Text($edit)
        $detailLines = @($details -split '\r?\n')
        foreach ($path in @($target,$stage,$record,$archived)) {
            Assert-True (@($detailLines | Where-Object { $_ -ceq $path }).Count -eq 1) "Full exact recovery path: $path"
        }
        $suffix = $archived.Substring(7)
        $volumeLine = @($details -split '\r?\n' | Where-Object { $_.StartsWith('\\?\Volume{',[StringComparison]::Ordinal) })
        Assert-True ($volumeLine.Count -eq 1 -and $volumeLine[0].Length -gt 49 -and
            $volumeLine[0].Substring(49) -ceq $suffix) 'Exact volume-bound target suffix'
        [RecoveryArchiveGuiProbe]::CheckDefaultCancel($dialog)
        Assert-True ($details.Contains('No existing file will be replaced.') -and
            $details.Contains('The original and staging file will remain.') -and
            $details.Contains('The archived record will no longer block ordinary extraction to the original target.')) 'Explicit archival limitations visible'
        if ($Case -eq 'Archive') {
            [RecoveryArchiveGuiProbe]::Click($dialog,$process.Id,6,'Archive record')
            $expected.Remove($recordName) | Out-Null
            $expected.Add($archivedName,$recordEvidence)
        } else {
            [RecoveryArchiveGuiProbe]::Click($dialog,$process.Id,2,'Cancel')
        }
    }
    if ($Case -ne 'Cancel') {
        $status = Wait-Dialog $process $false
        $message = if ($Case -eq 'Archive') {
            'Recovery record archived. The original and staging file remain. No extraction has been retried.'
        } elseif ($Case -eq 'MissingOriginal') {
            'Recovery refused or failed (Win32 error 1006). No retry will be attempted.'
        } else {
            'Recovery refused or failed (Win32 error 80). No retry will be attempted.'
        }
        Assert-True ([RecoveryArchiveGuiProbe]::StatusText($status,$message) -ceq $message) 'Exact recovery status notification'
        $ok = [RecoveryArchiveGuiProbe]::SoleOkId($status)
        Assert-True ($ok -in 1,2) 'Exactly one verified status OK button'
        [RecoveryArchiveGuiProbe]::Click($status,$process.Id,$ok,'OK')
    }
    if (-not $process.WaitForExit(15000)) { throw 'Recovery process did not exit' }
    $expectedExit = if ($Case -eq 'Archive') { 0 } elseif ($Case -eq 'Cancel') { 1223 } elseif ($Case -eq 'MissingOriginal') { 1006 } else { 80 }
    Assert-True ($process.ExitCode -eq $expectedExit) "Exact recovery process exit code $expectedExit"
    Assert-Inventory $expected (Get-Inventory $parent)
    $passed = $true
    Write-Host "PASS: real Salamander dedicated recovery archival dialog $Case"
}
finally {
    if ($null -ne $process) {
        if (-not $process.HasExited) { $process.Kill(); $process.WaitForExit() }
        $process.Dispose()
    }
    if ($passed) { [IO.Directory]::Delete($root,$true) }
    else { Write-Warning "Recovery fixture retained: $root" }
}

# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
# Only called by the isolated GUID-scoped GUI driver; no global keyboard input.
function Test-EnvironmentReloadGui {
    $nonce = [Environment]::GetEnvironmentVariable('OPENSAL_RELOAD_PROBE_ID')
    if ($nonce -cnotmatch '^[0-9a-f]{32}$') { throw 'Missing unique environment probe ID.' }
    $expected = [ordered]@{}
    $expected["OPENSAL_RELOAD_$($nonce)_VALUE"] = '東京-😀'
    $expected["OPENSAL_RELOAD_$($nonce)_大阪_🦎"] = 'Größe-🦎'
    $expected["ZZZ_OPENSAL_RELOAD_$nonce"] = 'ascii-control'
    foreach ($name in $expected.Keys) {
        Assert-True ([string]::Equals([Environment]::GetEnvironmentVariable($name),
            $expected[$name], [StringComparison]::Ordinal)) "Driver received fixture variable: $name"
    }
    Assert-True ((Read-PanelPath) -ceq $source) 'Environment probe owns the active source directory'
    $key = [Microsoft.Win32.Registry]::CurrentUser.OpenSubKey($testConfigurationKey + '\Config0\Configuration')
    if ($null -eq $key) { throw 'Missing upgraded isolated configuration.' }
    try {
        Assert-True ([int]$key.GetValue('Reload Environment Variables',0) -eq 1) 'Reload option enabled in upgraded isolated profile'
        Assert-True ([int]$key.GetValue('Close Shell Window',0) -eq 1) 'Probe command shell will close'
    }
    finally { $key.Dispose() }
    $pwsh = Join-Path $PSHOME 'pwsh.exe'
    if (-not [IO.File]::Exists($pwsh) -or $pwsh -match '[^\x20-\x7e]|["%!\^&|<>]') {
        throw 'Probe requires an existing ASCII PowerShell executable path without shell metacharacters.'
    }

    # Actual values come from the child, not from an expected-value echo.
    # Only fixture variables are recorded, not the user's full environment.
    $childSource = @'
param([string]$Nonce, [ValidateSet('before','after')][string]$Phase)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if ($Nonce -cnotmatch '^[0-9a-f]{32}$') { throw 'Invalid probe ID.' }
$record = [ordered]@{ nonce=$Nonce; phase=$Phase; childPid=$PID; error='' }
try {
    $self = Get-CimInstance Win32_Process -Filter "ProcessId=$PID" -OperationTimeoutSec 5
    if ($null -eq $self) { throw 'Child process identity unavailable.' }
    $shell = Get-CimInstance Win32_Process -Filter "ProcessId=$($self.ParentProcessId)" -OperationTimeoutSec 5
    if ($null -eq $shell) { throw 'Parent command shell identity unavailable.' }
    $record['shellPid'] = [uint32]$shell.ProcessId
    $record['shellName'] = [string]$shell.Name
    $record['hostPid'] = [uint32]$shell.ParentProcessId
    $variables = [Environment]::GetEnvironmentVariables()
    $record['variables'] = @(
        foreach ($name in @("OPENSAL_RELOAD_$($Nonce)_VALUE","OPENSAL_RELOAD_$($Nonce)_大阪_🦎","ZZZ_OPENSAL_RELOAD_$Nonce")) {
            $actualName = $null
            $actualValue = $null
            foreach ($candidate in $variables.Keys) {
                if ([string]::Equals([string]$candidate,$name,[StringComparison]::Ordinal)) {
                    $actualName = [string]$candidate
                    $actualValue = [string]$variables[$candidate]
                    break
                }
            }
            [pscustomobject]@{ Name=$actualName; Value=$actualValue }
        }
    )
    $record['temp'] = [Environment]::GetEnvironmentVariable('TEMP')
    $record['tmp'] = [Environment]::GetEnvironmentVariable('TMP')
}
catch { $record['error'] = $_.Exception.Message }
$marker = Join-Path $PSScriptRoot ($Phase + '.json')
$partial = $marker + '.tmp'
[IO.File]::WriteAllText($partial, ($record | ConvertTo-Json -Depth 5 -Compress))
[IO.File]::Move($partial,$marker)
if ($record.error) { exit 1 }
'@
    $probeFile = Join-Path $source 'environment-reload-probe.ps1'
    [IO.File]::WriteAllText($probeFile,$childSource,[Text.UTF8Encoding]::new($true))
    $probeHash = (Get-FileHash -LiteralPath $probeFile -Algorithm SHA256).Hash

    Add-Type -TypeDefinition @'
using System;
using System.Text;
using System.Runtime.InteropServices;
public static class OpenSalEnvironmentReloadNative {
    [DllImport("user32.dll")] private static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] private static extern IntPtr GetDlgItem(IntPtr h, int id);
    [DllImport("user32.dll", CharSet=CharSet.Unicode, ExactSpelling=true)]
    private static extern IntPtr FindWindowExW(IntPtr parent, IntPtr after, string cls, string name);
    [DllImport("user32.dll", CharSet=CharSet.Unicode, ExactSpelling=true)]
    private static extern int GetClassNameW(IntPtr h, StringBuilder cls, int size);
    [DllImport("user32.dll")] private static extern bool IsWindowEnabled(IntPtr h);
    [DllImport("user32.dll")] private static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] private static extern IntPtr GetParent(IntPtr h);
    [DllImport("user32.dll", EntryPoint="SendMessageTimeoutW", ExactSpelling=true, SetLastError=true)]
    private static extern IntPtr Send(IntPtr h,uint msg,UIntPtr w,IntPtr l,uint flags,uint timeout,out IntPtr result);
    [DllImport("user32.dll", EntryPoint="SendMessageTimeoutW", CharSet=CharSet.Unicode, ExactSpelling=true, SetLastError=true)]
    private static extern IntPtr SendText(IntPtr h,uint msg,UIntPtr w,string l,uint flags,uint timeout,out IntPtr result);
    [DllImport("user32.dll", EntryPoint="SendMessageTimeoutW", CharSet=CharSet.Unicode, ExactSpelling=true, SetLastError=true)]
    private static extern IntPtr ReadText(IntPtr h,uint msg,UIntPtr w,StringBuilder l,uint flags,uint timeout,out IntPtr result);
    [DllImport("user32.dll", EntryPoint="SendMessageTimeoutA", CharSet=CharSet.Ansi, ExactSpelling=true, SetLastError=true)]
    private static extern IntPtr SettingChange(IntPtr h,uint msg,UIntPtr w,string l,uint flags,uint timeout,out IntPtr result);

    private static void Verify(IntPtr h,uint pid,uint thread,string cls) {
        uint owner;
        var name = new StringBuilder(128);
        uint actualThread = GetWindowThreadProcessId(h,out owner);
        if(h == IntPtr.Zero || pid == 0 || actualThread == 0 || owner != pid ||
           (thread != 0 && actualThread != thread) || GetClassNameW(h,name,name.Capacity) == 0 ||
           name.ToString() != cls || !IsWindowEnabled(h) || !IsWindowVisible(h))
            throw new InvalidOperationException("Refusing input to unverified " + cls + " window.");
    }
    private static IntPtr Message(IntPtr h,uint msg,uint w,IntPtr l) {
        IntPtr result;
        if(Send(h,msg,new UIntPtr(w),l,2,5000,out result) == IntPtr.Zero)
            throw new InvalidOperationException("Window message " + msg + " failed: " + Marshal.GetLastWin32Error());
        return result;
    }
    public static void Execute(IntPtr main,uint pid,string command) {
        Verify(main,pid,0,"SalamanderMainWindowVer25");
        uint owner;
        uint thread = GetWindowThreadProcessId(main,out owner);
        Message(main,0x111,745,IntPtr.Zero); // CM_EDITLINE
        Verify(main,pid,thread,"SalamanderMainWindowVer25");
        IntPtr combo = GetDlgItem(main,955); // IDC_EDITWINDOW
        Verify(combo,pid,thread,"ComboBox");
        IntPtr edit = FindWindowExW(combo,IntPtr.Zero,"Edit",null);
        Verify(edit,pid,thread,"Edit");
        if(GetParent(combo) != main || GetParent(edit) != combo ||
           Message(combo,0x157,0,IntPtr.Zero) != IntPtr.Zero ||
           Message(edit,0x000e,0,IntPtr.Zero) != IntPtr.Zero)
            throw new InvalidOperationException("Command line is not the empty, closed test edit.");
        IntPtr result;
        if(SendText(edit,0x000c,UIntPtr.Zero,command,2,5000,out result) == IntPtr.Zero || result == IntPtr.Zero)
            throw new InvalidOperationException("Setting the probe command failed.");
        var observed = new StringBuilder(command.Length+1);
        if(ReadText(edit,0x000d,new UIntPtr((uint)observed.Capacity),observed,2,5000,out result) == IntPtr.Zero ||
           !String.Equals(observed.ToString(),command,StringComparison.Ordinal))
            throw new InvalidOperationException("Probe command did not round-trip exactly.");
        Verify(edit,pid,thread,"Edit");
        Message(edit,0x0102,13,new IntPtr(1)); // real CEditLine WM_CHAR / Enter handler
    }
    public static void Reload(IntPtr main,uint pid) {
        Verify(main,pid,0,"SalamanderMainWindowVer25");
        IntPtr result;
        if(SettingChange(main,0x001a,UIntPtr.Zero,"Environment",2,5000,out result) == IntPtr.Zero)
            throw new InvalidOperationException("WM_SETTINGCHANGE failed: " + Marshal.GetLastWin32Error());
        Verify(main,pid,0,"SalamanderMainWindowVer25");
    }
}
'@

    $previousChild = 0
    foreach ($phase in 'before','after') {
        if ($phase -eq 'after') {
            [OpenSalEnvironmentReloadNative]::Reload($mainWindowHandle,[uint32]$process.Id)
            Write-Host "PASS: targeted WM_SETTINGCHANGE Environment returned for PID $($process.Id)"
        }
        $marker = Join-Path $source ($phase + '.json')
        if ([IO.File]::Exists($marker) -or [IO.File]::Exists($marker + '.tmp')) { throw 'Stale environment probe marker.' }
        $command = '"{0}" -NoProfile -NonInteractive -File "environment-reload-probe.ps1" -Nonce {1} -Phase {2} & exit' -f $pwsh,$nonce,$phase
        [OpenSalEnvironmentReloadNative]::Execute($mainWindowHandle,[uint32]$process.Id,$command)
        Wait-Until { [IO.File]::Exists($marker) } "Environment probe child report: $phase" -TimeoutSecondsOverride 30
        $actual = [IO.File]::ReadAllText($marker) | ConvertFrom-Json
        if ($actual.error) { throw "Child probe $phase failed: $($actual.error)" }
        Assert-True ($actual.nonce -ceq $nonce -and $actual.phase -ceq $phase) "Fresh $phase report"
        Assert-True ($actual.childPid -gt 0 -and $actual.childPid -ne $previousChild -and
            $actual.shellPid -gt 0 -and $actual.shellName -ieq 'cmd.exe' -and
            $actual.hostPid -eq $process.Id) "Actual $phase command child belongs to Salamander PID $($process.Id)"
        # Wait for the owned processes even if the subsequent content assertion fails.
        $previousChild = $actual.childPid
        $childId = [int]$actual.childPid
        $probeShellPid = [int]$actual.shellPid
        Wait-Until { -not (Get-Process -Id $childId,$probeShellPid -ErrorAction SilentlyContinue) } "Owned $phase child and command shell exit" -TimeoutSecondsOverride 15
        Assert-True (@($actual.variables).Count -eq $expected.Count) "Complete $phase variable inventory"
        $index = 0
        foreach ($name in $expected.Keys) {
            $entry = $actual.variables[$index]
            $index++
            Assert-True ([string]::Equals($entry.Name,$name,[StringComparison]::Ordinal) -and
                [string]::Equals($entry.Value,$expected[$name],[StringComparison]::Ordinal)) "$phase exact UTF-16 variable $name"
        }
        Assert-True ([string]::Equals($actual.temp,$processTemp,[StringComparison]::Ordinal) -and
            [string]::Equals($actual.tmp,$processTemp,[StringComparison]::Ordinal)) "$phase isolated TEMP and TMP"
        Write-Host "PASS: $phase child PID=$childId shell PID=$probeShellPid"
    }
    Assert-True ((Get-FileHash -LiteralPath $probeFile -Algorithm SHA256).Hash -ceq $probeHash) 'Probe source bytes preserved'
    Write-Host 'PASS: actual Salamander Unicode environment startup and targeted reload regression.'
}

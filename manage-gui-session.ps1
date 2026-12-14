#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
<#
.SYNOPSIS
    Experimental, opt-in GUI regression session. One owned Salamander process
    per binary variant; existing functional assertions are reused.
.DESCRIPTION
    No change to manage.cmd or its test scripts. The source-pinned adapter
    changes only lifecycle, panel reset and timing namespace in memory.
    Ordinary host cases only. Fresh-start/isolated/instrumented cases are
    explicitly BLOCKED, never silently replaced or reported as PASS.
    Run on a dedicated, unlocked test desktop with all Salamander instances
    closed. The ordinary host uses the same normal profile as its original
    runner; use a test Windows account. No build or installation is performed.
    Each case uses a fresh STA PowerShell worker and original GUID fixture.
    A confirmed crash or hang allows a new owned process for the next case.
    A responsive but unresettable host blocks subsequent cases, rather than
    risking input to an unknown dialog or replaying a mutation.
.EXAMPLE
    pwsh -Sta -NoProfile -File .\manage-gui-session.ps1 --test-gui-baseline --test-gui-names --release
.EXAMPLE
    pwsh -Sta -NoProfile -File .\manage-gui-session.ps1 --test-gui-renamer --test-gui-zip-mutation --debug
#>
$sessionWatch=[Diagnostics.Stopwatch]::StartNew()
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$sessionCli = @($args)
$sessionScript = $PSCommandPath
$sessionRepo = $PSScriptRoot
$sessionDriverRelative = 'tools/release/tests/Test-SalamanderGui-LongPaths.ps1'
$sessionDriver = Join-Path $sessionRepo $sessionDriverRelative
$sessionDriverRoot = Split-Path -Parent $sessionDriver
$sessionExpectedBlob = '2cea5ed85408f489b122cb3da39e25899e4c9d68'

function Replace-SessionLiteral([string]$Text,[string]$Old,[string]$New) {
    # Get-SessionDriver normalizes the source to LF. Multiline literals in
    # this script can still contain CRLF after a Windows Git checkout.
    $Old = $Old.Replace("`r`n", "`n")
    $New = $New.Replace("`r`n", "`n")
    $i = $Text.IndexOf($Old,[StringComparison]::Ordinal)
    if ($i -lt 0 -or $Text.IndexOf($Old,$i+$Old.Length,[StringComparison]::Ordinal) -ge 0) {
        throw 'Shared session adapter anchor missing or ambiguous; review the driver before reuse.'
    }
    return $Text.Substring(0,$i) + $New + $Text.Substring($i+$Old.Length)
}
function Get-SessionDriver {
    $blob = & git -C $sessionRepo hash-object "--path=$sessionDriverRelative" $sessionDriver
    if ($LASTEXITCODE -ne 0 -or $blob -cne $sessionExpectedBlob) {
        throw "Shared session adapter requires reviewed driver blob $sessionExpectedBlob; got $blob. No GUI input sent."
    }
    $code = [IO.File]::ReadAllText($sessionDriver).Replace([string][char]13+[char]10,[string][char]10)
    $code = Replace-SessionLiteral $code 'Set-StrictMode -Version Latest
$ErrorActionPreference = ''Stop''' 'Set-StrictMode -Version Latest
$ErrorActionPreference = ''Stop''
$PSScriptRoot = $sessionDriverRoot'
    $code = Replace-SessionLiteral $code '$timingIdentity = ''driver-v1|''' '$timingIdentity = ''shared-session-v1|'''
    $code = Replace-SessionLiteral $code '    if (@(Get-Process salamand -ErrorAction SilentlyContinue).Count -gt 0) {
        throw ''Please close existing Salamander instances before running automated GUI tests.''
    }
    # Always override BOTH saved panel paths before LoadConfig restores them.
    # Previous GUI runs may have persisted a disposable fixture path which was
    # subsequently deleted. -p 2 makes the active test panel deterministic.
    # Quotes keep paths with spaces safe for Salamander''s command-line parser.
    $startupArgs = ''-l "{0}" -r "{0}" -p 2'' -f $source
    if ($ZipHostEncryption) {
        $startupArgs = ''-l "{0}" -r "{1}" -p 2'' -f $destination, $source
    }
    if ($LargeUnicodeCopyOnly) {
        $startupArgs = ''-l "{0}" -r "{1}" -p 2'' -f $largeCopyTargetDirectory, $source
    }
    # The first Salamander instance searches %TEMP% for SAL*.tmp left by
    # previous sessions. A test must neither prompt about nor delete files
    # belonging to the user or an earlier application run.
    $processTemp = Join-Path $root ''process-temp''
    if ($processTemp.Length -ge 240) {
        throw ''GUI test TEMP path is too long for native Salamander disk-cache paths.''
    }
    [void][IO.Directory]::CreateDirectory($processTemp)
    if ($IsolatedConfiguration) {
        Initialize-IsolatedGuiConfiguration
        if ($LegacyFindScenario -eq ''Baseline'') {
            # A0-02: populate only this process''s GUID-scoped old Config1.
            # The live 5.0 HKCU profile is never accessed.
            . (Join-Path $PSScriptRoot ''LegacyConfig-Canary.ps1'')
            $script:legacyConfigCanaryDigest = New-IsolatedLegacyConfigCanary -TestConfigurationKey $testConfigurationKey
        }
        if ($LegacyFindScenario -in ''Baseline'',''UnicodeRootIgnore'') {
            . (Join-Path $PSScriptRoot ''LegacyFind-GuiCases.ps1'')
            Initialize-LegacyFindBaseline
        }
        if ($LegacyFindScenario -in ''ExternalEditor'',''ExternalEditorNative'') {
            . (Join-Path $PSScriptRoot ''LegacyFind-GuiCases.ps1'')
            if ($LegacyFindScenario -eq ''ExternalEditorNative'') {
                Initialize-LegacyFindExternalEditorNative
            }
            else {
                Initialize-LegacyFindExternalEditor
            }
        }
        if ($LegacyFindScenario -in ''ExternalEditor'',''ExternalEditorNative'') {
            $editorLaunchMapping = [IO.MemoryMappedFiles.MemoryMappedFile]::CreateNew(
                (''Local\OpenSalamander.EditorTest.'' + $testConfigurationId), 4096)
        }
        if ($findClipboardTraceRequested) {
            $findClipboardMapping = [IO.MemoryMappedFiles.MemoryMappedFile]::CreateNew(
                (''Local\OpenSalamander.FindClipboardTest.'' + $testConfigurationId), 16384)
        }
        if ($LegacyFindScenario -eq ''Cancel'') {
            $prefix = ''Local\OpenSalamander.FindTest.'' + $testConfigurationId
            $created = $false
            $findTestReached = [Threading.EventWaitHandle]::new($false, ''ManualReset'', "$prefix.reached", [ref]$created)
            if (-not $created) { throw ''Refusing to reuse an existing Find checkpoint.'' }
            $findTestCancelled = [Threading.EventWaitHandle]::new($false, ''ManualReset'', "$prefix.cancelled", [ref]$created)
            if (-not $created) { throw ''Refusing to reuse an existing Find cancellation event.'' }
        }
        if ($LargeUnicodeCopyOnly -or $SavedUnicodeStartOnIdle) {
            $eventPrefix = ''Local\OpenSalamander.CopyTest.'' + $testConfigurationId
            $created = $false
            $copyTestReached = [Threading.EventWaitHandle]::new($false, [Threading.EventResetMode]::ManualReset, $eventPrefix + ''.reached'', [ref]$created)
            if (-not $created) { throw ''Refusing to reuse an existing copy test checkpoint.'' }
            $copyTestContinue = [Threading.EventWaitHandle]::new($false, [Threading.EventResetMode]::ManualReset, $eventPrefix + ''.continue'', [ref]$created)
            if (-not $created) { throw ''Refusing to reuse an existing copy test continuation.'' }
        }
        $process = Start-Process -FilePath $SalamanderExe -ArgumentList $startupArgs `
            -WorkingDirectory (Split-Path -Parent $SalamanderExe) `
            -Environment @{
                TEMP = $processTemp; TMP = $processTemp; OPENSAL_GUI_TEST_ID = $testConfigurationId
                OPENSAL_GUI_COPY_TEST_GATE = $(if ($LargeUnicodeCopyOnly -or $SavedUnicodeStartOnIdle) { ''1'' } else { ''0'' })
                OPENSAL_GUI_FIND_TEST_GATE = $(if ($LegacyFindScenario -eq ''Cancel'') { ''1'' } else { ''0'' })
                OPENSAL_GUI_FIND_MAP_FAILURE_FIXTURE = $(if ($LegacyFindScenario -eq ''Baseline'') {
                    Join-Path $root ''find\log-map-failure\map-failure-東京-😀.txt''
                } else { $null })
                OPENSAL_GUI_FIND_CLIPBOARD_TRACE = $(if ($findClipboardTraceRequested) { ''1'' } else { ''0'' })
                OPENSAL_GUI_EDITOR_TEST_GATE = $(if ($LegacyFindScenario -in ''ExternalEditor'',''ExternalEditorNative'') { ''1'' } else { ''0'' })
                OPENSAL_GUI_EDITOR_PROBE_EXE = $(if ($LegacyFindScenario -eq ''ExternalEditor'') { Join-Path $PSHOME ''pwsh.exe'' } else { $null })
            } -PassThru
    }
    else {
        $process = Start-Process -FilePath $SalamanderExe -ArgumentList $startupArgs `
            -WorkingDirectory (Split-Path -Parent $SalamanderExe) `
            -Environment @{ TEMP = $processTemp; TMP = $processTemp } -PassThru
    }' '    # Session wrapper owns the process and its lifetime; no ordinary test may launch another.
    $process = Get-SessionProcess $sessionSpec
    $processTemp = [string]$sessionSpec.ProcessTemp'
    $code = Replace-SessionLiteral $code '    Wait-ForGuiTitle
    if ($LegacyFindScenario -eq ''Baseline'')' '    Wait-ForGuiTitle
    $sessionLeft = if ($ZipHostEncryption) { $destination } else { $source }
    Set-SessionPanels -LeftPath $sessionLeft -RightPath $source
    if ($LegacyFindScenario -eq ''Baseline'')'
    $code = Replace-SessionLiteral $code '    if ($null -ne $process) {
        $testConfigurationCleanupAllowed = $false
        try {
            $process.Refresh()
            $testConfigurationCleanupAllowed = $process.HasExited
            if (-not $process.HasExited) {
                # CloseMainWindow invokes Salamander''s SaveConfig, persisting
                # paths into the soon-to-be-deleted disposable fixture and
                # overwriting the user''s saved panel paths. The process belongs
                # exclusively to this test; terminate it without invoking that
                # normal configuration-save path.
                $process.Kill()
                $testConfigurationCleanupAllowed = $process.WaitForExit(10000)
                if (-not $testConfigurationCleanupAllowed) {
                    Write-Warning "Test Salamander PID $($process.Id) did not exit after termination."
                }
            }
        }
        catch { Write-Warning "Could not stop isolated test app: $($_.Exception.Message)" }
        $process.Dispose()
    }' '    # Detach the panels from disposable files BEFORE the original fixture cleanup.
    # No process restart for a regular assertion failure.
    $testConfigurationCleanupAllowed = $false
    if ($null -ne $process) {
        try {
            $process.Refresh()
            if (-not $process.HasExited) {
                # The original refusal cases intentionally leave their verified
                # terminal error open for isolated-process teardown. Reuse
                # requires acknowledging only that error after all assertions.
                if ($passed -and [string]::IsNullOrEmpty($primaryGuiFailure) -and
                    $SevenZipHostCase -in @(''UnicodeDirectoryOverwriteLockedTarget'',''UnicodeDirectoryOverwriteAdsTarget'',''UnicodeDirectoryOverwriteAclPreflight'')) {
                    Complete-SessionArchiveRefusal -Case $SevenZipHostCase
                }
                Set-SessionPanels -LeftPath $sessionSpec.Left -RightPath $sessionSpec.Right
                $testConfigurationCleanupAllowed = $true
                $script:sessionResetOk = $true
            }
        }
        catch { Write-Warning "Shared session reset failed: $($_.Exception.Message)" }
        finally { $process.Dispose() }
    }
    if (-not $testConfigurationCleanupAllowed) { $KeepFixture = $true }'
    $code = Replace-SessionLiteral $code '    if (($IsolatedConfiguration -or $ZipHostEncryption -or $RenamerHostCase) -and ($clipboardRestorationFailed -or -not $testConfigurationCleanupAllowed)) {' '    if ($clipboardRestorationFailed -or $clipboardOwnerShutdownFailed -or -not $clipboardSnapshotValid) {
        $script:sessionResetOk = $false
        throw ''Shared session clipboard cleanup failed.''
    }
    if (-not $script:sessionResetOk) {
        throw (''Shared session could not be reset; original failure: '' + $primaryGuiFailure)
    }
    if (($IsolatedConfiguration -or $ZipHostEncryption -or $RenamerHostCase) -and ($clipboardRestorationFailed -or -not $testConfigurationCleanupAllowed)) {'
    $tokens = $null; $errors = $null
    $null = [System.Management.Automation.Language.Parser]::ParseInput($code,[ref]$tokens,[ref]$errors)
    if (@($errors).Count -ne 0) { throw ('Adapted driver does not parse: ' + ($errors -join '; ')) }
    return $code
}

function Initialize-SessionNative {
    Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Text;
public static class OpenSalSharedSession {
    private delegate bool EnumProc(IntPtr w,IntPtr p);
    [StructLayout(LayoutKind.Sequential)] private struct Rect { public int L,T,R,B; }
    [StructLayout(LayoutKind.Sequential)] private struct GuiInfo {
        public uint Size,Flags; public IntPtr Active,Focus,Capture,MenuOwner,MoveSize,Caret; public Rect CaretRect;
    }
    [DllImport("user32.dll")] private static extern bool EnumWindows(EnumProc cb,IntPtr p);
    [DllImport("user32.dll")] private static extern bool EnumChildWindows(IntPtr w,EnumProc cb,IntPtr p);
    [DllImport("user32.dll")] private static extern uint GetWindowThreadProcessId(IntPtr w,out uint pid);
    [DllImport("user32.dll",CharSet=CharSet.Unicode)] private static extern int GetClassName(IntPtr w,StringBuilder b,int n);
    [DllImport("user32.dll")] private static extern bool IsWindowVisible(IntPtr w);
    [DllImport("user32.dll")] private static extern bool IsWindowEnabled(IntPtr w);
    [DllImport("user32.dll")] private static extern bool IsHungAppWindow(IntPtr w);
    [DllImport("user32.dll")] private static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] private static extern bool GetGUIThreadInfo(uint t,ref GuiInfo i);
    [DllImport("user32.dll")] private static extern int GetDlgCtrlID(IntPtr w);
    [DllImport("user32.dll")] private static extern bool GetWindowRect(IntPtr w,out Rect r);
    [DllImport("user32.dll",SetLastError=true)] private static extern IntPtr SendMessageTimeout(IntPtr w,uint m,UIntPtr a,IntPtr b,uint f,uint timeout,out UIntPtr result);
    private static string ClassOf(IntPtr w) { var b=new StringBuilder(256); GetClassName(w,b,b.Capacity); return b.ToString(); }
    private static bool Owned(IntPtr w,uint expected) { uint actual; return w!=IntPtr.Zero && GetWindowThreadProcessId(w,out actual)!=0 && actual==expected; }
    private static bool MainWindow(uint pid,out IntPtr main,out bool extra) {
        var mains=new List<IntPtr>(); bool other=false;
        if(!EnumWindows((w,p)=>{
            if(Owned(w,pid) && IsWindowVisible(w)) {
                string c=ClassOf(w);
                if(c=="SalamanderMainWindowVer25") mains.Add(w);
                else if(c!="tooltips_class32" && c!="MSCTFIME UI" && c!="IME") other=true;
            }
            return true;
        },IntPtr.Zero)) { main=IntPtr.Zero; extra=true; return false; }
        main=mains.Count==1?mains[0]:IntPtr.Zero; extra=other; return mains.Count==1;
    }
    public static string State(uint pid) {
        IntPtr main; bool extra;
        if(!MainWindow(pid,out main,out extra)) return "Unknown";
        UIntPtr result;
        if(SendMessageTimeout(main,0,UIntPtr.Zero,IntPtr.Zero,2,750,out result)==IntPtr.Zero)
            return IsHungAppWindow(main)?"Hung":"Unknown";
        return !extra && IsWindowEnabled(main)?"Ready":"Blocked";
    }
    // Return 1/2 only for one of the two owned, visible file lists with
    // actual keyboard focus. Geometry also handles vertically split panels.
    public static int FocusSide(IntPtr main,uint pid) {
        IntPtr verified; bool extra;
        if(!MainWindow(pid,out verified,out extra) || verified!=main || extra ||
           !IsWindowEnabled(main) || GetForegroundWindow()!=main) return 0;
        uint owner; uint thread=GetWindowThreadProcessId(main,out owner);
        if(owner!=pid || thread==0) return 0;
        var info=new GuiInfo(); info.Size=(uint)Marshal.SizeOf(typeof(GuiInfo));
        if(!GetGUIThreadInfo(thread,ref info)) return 0;
        var lists=new List<IntPtr>();
        EnumChildWindows(main,(w,p)=>{
            if(Owned(w,pid) && IsWindowVisible(w) && GetDlgCtrlID(w)==950 &&
               ClassOf(w)=="SalamanderItemsBox") lists.Add(w);
            return true;
        },IntPtr.Zero);
        if(lists.Count!=2 || !lists.Contains(info.Focus)) return 0;
        Rect a,b;
        if(!GetWindowRect(lists[0],out a) || !GetWindowRect(lists[1],out b) ||
           (a.L==b.L && a.T==b.T)) return 0;
        IntPtr right=(a.L>b.L || (a.L==b.L && a.T>b.T))?lists[0]:lists[1];
        return info.Focus==right?2:1;
    }
}
'@
}

function Get-SessionProcess($Spec) {
    $app = Get-Process -Id ([int]$Spec.Pid) -ErrorAction Stop
    try {
        if ($app.HasExited -or $app.StartTime.ToUniversalTime().Ticks -ne [long]$Spec.StartTicks -or
            -not [string]::Equals($app.Path,[string]$Spec.Exe,[StringComparison]::OrdinalIgnoreCase) -or
            $app.SessionId -ne [Diagnostics.Process]::GetCurrentProcess().SessionId) {
            throw 'Session PID, start time, executable or desktop session does not match.'
        }
        $others = @(Get-Process salamand -ErrorAction SilentlyContinue | Where-Object Id -ne $app.Id)
        if ($others.Count -ne 0) { throw 'Foreign Salamander process present; no GUI input permitted.' }
        return $app
    }
    catch { $app.Dispose(); throw }
}
function Complete-SessionArchiveRefusal([string]$Case) {
    $expectedCode = if ($Case -ceq 'UnicodeDirectoryOverwriteLockedTarget') { '0x00000020' } else { '0x00000032' }
    $expectedDetail = switch -CaseSensitive ($Case) {
        'UnicodeDirectoryOverwriteLockedTarget' { 'Overwrite: open existing target' }
        'UnicodeDirectoryOverwriteAdsTarget' { 'Overwrite: target contains named data streams' }
        'UnicodeDirectoryOverwriteAclPreflight' { 'Overwrite: original and staged security descriptor bytes differ' }
        default { throw 'No reviewed archive refusal cleanup for this case.' }
    }
    $ownerId = [uint32]$process.Id
    $observed = [ZipHostDialogs]::ArchiveCopyError($mainWindowHandle,$ownerId)
    $prefix = 'Copy Error | '
    if ([string]::IsNullOrEmpty($observed) -or -not $observed.StartsWith($prefix,[StringComparison]::Ordinal)) {
        throw 'Expected verified terminal archive refusal missing; no dialog acknowledged.'
    }
    $message = $observed.Substring($prefix.Length)
    if (-not $message.Contains($expectedCode,[StringComparison]::OrdinalIgnoreCase) -or
        -not $message.TrimEnd().EndsWith($expectedDetail,[StringComparison]::Ordinal)) {
        throw "Unexpected terminal archive refusal; no dialog acknowledged: $observed"
    }
    # Reuse the driver's exact-message, PID, owner, class and IDOK checks.
    # No keyboard input, no retry of the mutation, no generic dialog dismissal.
    $dialog = [SalamanderGuiNative]::FindVerifiedRegressionPrompt($mainWindowHandle,$ownerId,'Copy Error',$message)
    if ($dialog -eq [IntPtr]::Zero) { throw 'Cannot identify exact archive refusal OK dialog.' }
    [SalamanderGuiNative]::ConfirmVerifiedRegressionPrompt($mainWindowHandle,$ownerId,$dialog,'Copy Error',$message)
    Wait-Until {
        $process.Refresh()
        if ($process.HasExited) { throw 'Host exited after archive refusal acknowledgement.' }
        [OpenSalSharedSession]::State($ownerId) -eq 'Ready'
    } 'shared session idle after verified archive refusal' -TimeoutSecondsOverride 15
    Write-Host "PASS: shared session acknowledged verified $Case refusal; host ready."
}

function Set-SessionPanels {
    param([string]$LeftPath,[string]$RightPath)
    $state = [OpenSalSharedSession]::State([uint32]$process.Id)
    if ($state -ne 'Ready') {
        Write-Host "Shared session panel reset rejected: state=$state"
        Write-GuiWindowDiagnostics -OwnerProcessId ([uint32]$process.Id) -ExpectedMainWindow $mainWindowHandle
        throw 'Host not idle with exactly one visible main window; refusing panel reset.'
    }
    Focus-TestProcess
    Restore-FilePanelFocus -ExpectedPath (Read-PanelPath)
    $side = [OpenSalSharedSession]::FocusSide($mainWindowHandle,[uint32]$process.Id)
    if ($side -notin 1,2) { throw 'Cannot identify active file panel.' }
    if ($side -eq 2) {
        Send-Keys '{TAB}'
        Wait-Until { [OpenSalSharedSession]::FocusSide($mainWindowHandle,[uint32]$process.Id) -eq 1 } 'shared session left panel focus'
    }
    Go-ToPath $LeftPath
    Restore-FilePanelFocus -ExpectedPath $LeftPath
    Assert-True ([OpenSalSharedSession]::FocusSide($mainWindowHandle,[uint32]$process.Id) -eq 1) 'shared session exact left panel'
    Send-Keys '{TAB}'
    Wait-Until { [OpenSalSharedSession]::FocusSide($mainWindowHandle,[uint32]$process.Id) -eq 2 } 'shared session right panel focus'
    Go-ToPath $RightPath
    Restore-FilePanelFocus -ExpectedPath $RightPath
    Assert-True ([OpenSalSharedSession]::FocusSide($mainWindowHandle,[uint32]$process.Id) -eq 2) 'shared session exact right panel'
}
function Get-ValidatedCases([string]$Parameter) {
    $tokens=$null; $errors=$null
    $ast=[System.Management.Automation.Language.Parser]::ParseFile($sessionDriver,[ref]$tokens,[ref]$errors)
    if (@($errors).Count -ne 0) { throw 'Original GUI driver parse failed.' }
    $parameterAst=@($ast.ParamBlock.Parameters | Where-Object { $_.Name.VariablePath.UserPath -eq $Parameter })
    if ($parameterAst.Count -ne 1) { throw "Missing driver parameter $Parameter" }
    $validate=@($parameterAst[0].Attributes | Where-Object { $_.TypeName.Name -eq 'ValidateSet' })
    if ($validate.Count -ne 1) { throw "Missing ValidateSet for $Parameter" }
    foreach ($arg in $validate[0].PositionalArguments) {
        if ($arg -isnot [System.Management.Automation.Language.StringConstantExpressionAst]) {
            throw "Unexpected dynamic case in $Parameter"
        }
        $arg.Value
    }
}

# Worker is invoked only by the owning session, with one case and an exact
# process identity. It never starts or kills Salamander itself.
if ($sessionCli.Count -eq 2 -and $sessionCli[0] -eq '--internal-worker') {
    if (-not $IsWindows -or [Threading.Thread]::CurrentThread.GetApartmentState() -ne 'STA') { exit 2 }
    [Console]::OutputEncoding=[Text.UTF8Encoding]::new($false)
    $sessionSpec = Get-Content -LiteralPath $sessionCli[1] -Raw | ConvertFrom-Json
    if ([string]::IsNullOrWhiteSpace($env:OPENSAL_SHARED_SESSION_TOKEN) -or
        $env:OPENSAL_SHARED_SESSION_TOKEN -cne $sessionSpec.Token) { throw 'Missing session authorization.' }
    $sessionOwner = Get-Process -Id ([int]$sessionSpec.OwnerPid) -ErrorAction Stop
    try {
        if ($sessionOwner.StartTime.ToUniversalTime().Ticks -ne [long]$sessionSpec.OwnerTicks -or
            $sessionOwner.SessionId -ne [Diagnostics.Process]::GetCurrentProcess().SessionId) {
            throw 'Session owner no longer verified.'
        }
    }
    finally { $sessionOwner.Dispose() }
    $script:sessionResetOk=$false
    $sessionWorkerError=''
    $passed=$false
    try {
        Initialize-SessionNative
        $sessionCode=Get-SessionDriver
        $sessionParameters=@{SalamanderExe=[string]$sessionSpec.Exe}
        foreach ($prop in $sessionSpec.Parameters.PSObject.Properties) {
            $sessionParameters[$prop.Name]=$prop.Value
        }
        # The approved matrix never enables startup-isolated or special-gate
        # cases. Refuse even a malformed worker manifest.
        foreach ($key in $sessionParameters.Keys) {
            if ($key -notin @('SalamanderExe','BaselineOnly','MaximumPathOnly','ShortOperationsOnly','ShortUnicodeOnly',
                'ShortUnicodeRenameOnly','ShortUnicodeRecycleOnly','ShortUnicodePermanentDeleteOnly','ShortUnicodeParentOnly',
                'VerifyRecycleRestore','ShortUnicodeTransferOnly','ShortUnicodeTransferCollisionOnly','ShortUnicodeBestFitOnly',
                'ShortUnicodeCollisionOnly','ShortUnicodeRowIdentityOnly','ShortUnicodeMultiSelectOnly',
                'ShortUnicodeDirectoryRenameOnly','ShortUnicodeUnsafeOperationsOnly','UnicodeFindOnly',
                'ZipHostEncryption','ZipHostSevenZip','ZipHostMutation','SevenZipHostCase','RenamerHostCase','UnicodeOpenCase')) {
                throw "Unsupported worker parameter $key"
            }
        }
        $sessionBlock=[scriptblock]::Create($sessionCode)
        # Dot-source in the worker script scope: original $script: variables
        # and bare references must have the same lifetime as in -File.
        . $sessionBlock @sessionParameters
    }
    catch {
        $sessionWorkerError=$_.Exception.Message
        Write-Host "SESSION CASE ERROR: $sessionWorkerError"
    }
    finally {
        $sessionWorkerPassed=[bool]($passed -and $script:sessionResetOk -and -not $sessionWorkerError)
        [pscustomobject]@{Passed=$sessionWorkerPassed; ResetOk=[bool]$script:sessionResetOk; Error=$sessionWorkerError} |
            ConvertTo-Json -Compress | Set-Content -LiteralPath $sessionSpec.Result -Encoding utf8
    }
    if (-not $sessionWorkerPassed) { exit 1 }
    exit 0
}

$sessionSingles=[ordered]@{
    '--test-gui-baseline'='BaselineOnly'
    '--test-gui-operations-baseline'='ShortOperationsOnly'
    '--test-gui-unsafe-unicode-operations'='ShortUnicodeUnsafeOperationsOnly'
    '--test-gui-unicode-transfer-collision'='ShortUnicodeTransferCollisionOnly'
    '--test-gui-unicode-recycle'='ShortUnicodeRecycleOnly'
    '--test-gui-unicode-permanent-delete'='ShortUnicodePermanentDeleteOnly'
    '--test-gui-unicode-parent'='ShortUnicodeParentOnly'
    '--test-gui-unicode-transfer'='ShortUnicodeTransferOnly'
    '--test-gui-unicode-rename'='ShortUnicodeRenameOnly'
    '--test-gui-bestfit'='ShortUnicodeBestFitOnly'
    '--test-gui-unicode-directory-rename'='ShortUnicodeDirectoryRenameOnly'
    '--test-gui-unicode-multiselect'='ShortUnicodeMultiSelectOnly'
    '--test-gui-row-identities'='ShortUnicodeRowIdentityOnly'
    '--test-gui-name-collisions'='ShortUnicodeCollisionOnly'
    '--test-gui-names'='ShortUnicodeOnly'
    '--test-gui-unicode-find'='UnicodeFindOnly'
    '--test-gui-max-path'='MaximumPathOnly'
    '--test-gui'=''
}
$sessionGroups=@('--test-gui-unicode-open','--test-gui-zip-host','--test-gui-zip-unicode-tree','--test-gui-zip-mutation','--test-gui-zip-unicode-delete','--test-gui-zip-unicode-create','--test-gui-zip-unicode-create-long-target','--test-gui-zip-unicode-create-long-source','--test-gui-zip-unicode-create-cancel','--test-gui-zip-unicode-create-collision','--test-gui-zip-unicode-add','--test-gui-7zip-host','--test-gui-7zip-resolved-recovery','--test-gui-renamer','--test-recycle-restore')
$sessionBlocked=[ordered]@{
    '--test-gui-archive-recovery'='Dedicated recovery startup mode must run in a separate process; use manage.cmd --test-gui-archive-recovery'
    '--test-gui-large-unicode-copy'='Instrumented copy startup and independent checkpoints'
    '--test-gui-large-unicode-parent-copy'='Instrumented copy startup and independent checkpoints'
    '--test-gui-long-history'='Isolated configuration startup'
    '--test-gui-long-clipboard'='Isolated configuration startup'
    '--test-gui-environment-reload'='Requires fresh inherited process environment and isolated startup; use manage.cmd --test-gui-environment-reload'
    '--test-gui-saved-unicode-copy-filter'='Saved F5 file/recursive filters, directory/file metadata including NTFS compression and ACLs, ADS, target-identity races and self-copy containment scenarios require an isolated startup profile'
    '--test-gui-saved-unicode-ignore-ads'='Saved F5 options require an isolated startup profile'
    '--test-gui-saved-unicode-copy-speed'='Saved F5 options require an isolated startup profile'
    '--test-gui-saved-unicode-copy-attributes'='Saved F5 attribute and security options require separate isolated startup profiles'
    '--test-gui-saved-unicode-start-on-idle'='The F5 queue test requires an isolated startup profile and a worker checkpoint'
    '--test-gui-temp-delete'='Isolated startup with permanent-delete configuration'
    '--test-gui-legacy-find'='Independent startup profiles, configuration canary and instrumentation'
    '--test-gui-viewer-reliability'='Independent isolated viewer launches'
    '--test-legacy-find-efs'='Isolated EFS runner'
    '--test-legacy-find-near-limit'='Isolated Find runner'
    '--test-cross-volume-ads'='Isolated cross-volume runner'
    '--test-cross-volume-recursive-refusal'='Isolated cross-volume runner'
    '--test-cross-volume-recursive-move'='Isolated cross-volume runner'
    '--test-plugin-load'='Independent WIC prerequisite, plugin trust and initial loading state'
    '--test-pictview-host'='Separate clean-start F3 host driver'
    '--test-plugin-pictview-unicode'='Separate clean-start F3 host driver'
    '--test-pictview-window'='Separate native WIC window runner, not a Salamander host case'
    '--test-gui-manual'='Manual gate, no automated assertion'
    '--diagnose-gui'='Separate A/B diagnostic with startup and dump contracts'
}
$sessionAliases=[ordered]@{
    '--test-plugin-renamer'=@('--test-gui-renamer')
    '--test-plugin-zip'=@('--test-gui-zip-host','--test-gui-zip-mutation')
    '--test-plugin-7z'=@('--test-gui-7zip-host')
    '--test-plugin-pictview'=@('--test-pictview-window','--test-pictview-host')
}
$sessionSupported=@($sessionSingles.Keys)+$sessionGroups
$sessionKnown=$sessionSupported+@($sessionBlocked.Keys)+@($sessionAliases.Keys)
if ($sessionCli.Count -eq 0 -or @($sessionCli | Where-Object {$_ -in '--help','-h','/?'}).Count -gt 0) {
    Write-Host 'manage-gui-session.ps1 [--release] [--debug] <GUI options> [--list]'
    Write-Host 'Experimental; one Salamander per variant; --test-all = GUI-only, includes explicit BLOCKED groups.'
    Write-Host 'Supported selectors:'
    $sessionSupported | ForEach-Object { Write-Host "  $_" }
    Write-Host 'GUI-only aliases (native/SFX parts not selected):'
    $sessionAliases.Keys | ForEach-Object { Write-Host "  $_" }
    Write-Host 'Recognized but blocked in shared mode:'
    $sessionBlocked.Keys | ForEach-Object { Write-Host "  $_ : $($sessionBlocked[$_])" }
    Write-Host 'Use --list for a concrete plan; --check validates the pinned adapter and parameter matrix without starting Salamander.'
    exit 0
}
$sessionSet=[Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($option in $sessionCli) {
    if ($option -notin ($sessionKnown+@('--release','--debug','--test-all','--list','--check'))) {
        throw "Unknown GUI session option: $option"
    }
    [void]$sessionSet.Add($option)
}
foreach ($alias in $sessionAliases.Keys) {
    if ($sessionSet.Contains($alias)) {
        foreach ($option in $sessionAliases[$alias]) { [void]$sessionSet.Add($option) }
    }
}
if ($sessionSet.Contains('--test-all')) {
    foreach ($option in $sessionSupported) { [void]$sessionSet.Add($option) }
    foreach ($option in $sessionBlocked.Keys) {
        if ($option -notin '--test-gui-manual','--diagnose-gui') { [void]$sessionSet.Add($option) }
    }
}
function Write-SessionReport {
    [pscustomobject]@{
        SourceHead=$sessionHead; TrackedTreeClean=($sessionDirty.Count -eq 0); DriverBlob=$sessionExpectedBlob
        Experimental=$true; PlanEntries=$sessionPlan.Count
        Passed=@($sessionResults | Where-Object Status -eq 'PASS').Count
        Failed=@($sessionResults | Where-Object Status -eq 'FAIL').Count
        Blocked=@($sessionResults | Where-Object Status -eq 'BLOCKED').Count
        Starts=$sessionStarts.ToArray(); DurationMs=$sessionWatch.ElapsedMilliseconds
        SessionError=$sessionFailure; Results=$sessionResults.ToArray()
    } | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $sessionReport -Encoding utf8
}
function Add-SessionResult([string]$Name,[string]$Status,[string]$Detail,[long]$Duration,[int]$CaseProcessId=0,[string]$Log='') {
    $sessionResults.Add([pscustomobject]@{Name=$Name;Status=$Status;Detail=$Detail;DurationMs=$Duration;ProcessId=$CaseProcessId;Log=$Log})
    $color=switch ($Status) { PASS { 'Green' } FAIL { 'Red' } default { 'Yellow' } }
    Write-Host "$Status - $Name - $Detail ($Duration ms, PID $CaseProcessId)" -ForegroundColor $color
    Write-SessionReport
}

# The workers are console applications, but must never create or attach
# a visible console window on the interactive GUI test desktop.
function Start-SessionWorkerProcess([string[]]$Arguments,[hashtable]$Environment=@{}) {
    $info=[Diagnostics.ProcessStartInfo]::new((Join-Path $PSHOME 'pwsh.exe'))
    $info.UseShellExecute=$false
    $info.CreateNoWindow=$true
    $info.RedirectStandardOutput=$true
    $info.RedirectStandardError=$true
    $info.StandardOutputEncoding=[Text.Encoding]::UTF8
    $info.StandardErrorEncoding=[Text.Encoding]::UTF8
    # Without an explicit format, pwsh -EncodedCommand serializes redirected
    # diagnostic streams as CLIXML. Both worker modes use plain-text pipes.
    $info.ArgumentList.Add('-OutputFormat')
    $info.ArgumentList.Add('Text')
    foreach ($argument in $Arguments) { $info.ArgumentList.Add($argument) }
    foreach ($key in $Environment.Keys) { $info.Environment[$key]=[string]$Environment[$key] }
    $worker=[Diagnostics.Process]::Start($info)
    if ($null -eq $worker) { throw 'Could not start GUI worker.' }
    return $worker
}

# Drain both pipes concurrently. Only the parent writes to the visible
# console and to the per-case logs; the watchdog remains independent of
# output activity. Flush each complete line (including the final partial line).
function Wait-SessionWorkerOutput($Worker,[string]$OutPath,[string]$ErrPath,[int]$TimeoutMs=600000) {
    $clock=[Diagnostics.Stopwatch]::StartNew()
    $exitClock=$null
    $timedOut=$false
    $outLog=$null
    $errLog=$null
    try {
        $outLog=[IO.StreamWriter]::new($OutPath,$false,[Text.UTF8Encoding]::new($false))
        $errLog=[IO.StreamWriter]::new($ErrPath,$false,[Text.UTF8Encoding]::new($false))
        $outLog.AutoFlush=$true
        $errLog.AutoFlush=$true
        $outTask=$Worker.StandardOutput.ReadLineAsync()
        $errTask=$Worker.StandardError.ReadLineAsync()
        while ($true) {
            if (-not $Worker.HasExited -and $clock.ElapsedMilliseconds -ge $TimeoutMs) {
                $timedOut=$true
                try { $Worker.Kill() }
                catch { if (-not $Worker.HasExited) { throw } }
                if (-not $Worker.WaitForExit(10000)) { throw 'GUI worker did not exit after watchdog termination.' }
            }
            if ($Worker.HasExited -and $null -eq $exitClock) {
                $exitClock=[Diagnostics.Stopwatch]::StartNew()
            }
            $activity=$false
            if ($null -ne $outTask -and $outTask.IsCompleted) {
                $line=$outTask.GetAwaiter().GetResult()
                if ($null -eq $line) { $outTask=$null }
                else {
                    $outLog.WriteLine($line)
                    Write-Host $line
                    $outTask=$Worker.StandardOutput.ReadLineAsync()
                }
                $activity=$true
            }
            if ($null -ne $errTask -and $errTask.IsCompleted) {
                $line=$errTask.GetAwaiter().GetResult()
                if ($null -eq $line) { $errTask=$null }
                else {
                    $errLog.WriteLine($line)
                    Write-Host $line
                    $errTask=$Worker.StandardError.ReadLineAsync()
                }
                $activity=$true
            }
            if ($Worker.HasExited -and $null -eq $outTask -and $null -eq $errTask) { break }
            if ($null -ne $exitClock -and $exitClock.ElapsedMilliseconds -ge 10000) {
                throw 'GUI worker output pipes did not close after process exit.'
            }
            if (-not $activity) { Start-Sleep -Milliseconds 50 }
        }
        return $timedOut
    }
    finally {
        if ($null -ne $outLog) { $outLog.Dispose() }
        if ($null -ne $errLog) { $errLog.Dispose() }
    }
}

function Test-SessionWorkerOutput {
    $checkRoot=Join-Path ([IO.Path]::GetTempPath()) ('OpenSal-SessionOutput-'+[guid]::NewGuid().ToString('N'))
    $null=[IO.Directory]::CreateDirectory($checkRoot)
    $outPath=Join-Path $checkRoot 'stdout.log'
    $errPath=Join-Path $checkRoot 'stderr.log'
    $worker=$null
    try {
        # The child refuses to finish until both first lines are visible in
        # the parent's logs. This fails if output is buffered until exit.
        $probe=@'
$ErrorActionPreference='Stop'
[Console]::OutputEncoding=[Text.UTF8Encoding]::new($false)
Write-Host 'stdout-first'
[Console]::Error.WriteLine('stderr-first')
function Read-ProbeLog([string]$Path) {
    if (-not [IO.File]::Exists($Path)) { return '' }
    $stream=[IO.File]::Open($Path,'Open','Read','ReadWrite')
    $reader=[IO.StreamReader]::new($stream)
    try { return $reader.ReadToEnd() } finally { $reader.Dispose() }
}
$clock=[Diagnostics.Stopwatch]::StartNew()
while ($clock.ElapsedMilliseconds -lt 5000) {
    if ((Read-ProbeLog $env:OPENSAL_PROBE_OUT).Contains('stdout-first') -and
        (Read-ProbeLog $env:OPENSAL_PROBE_ERR).Contains('stderr-first')) {
        [Console]::Out.Write('stdout-last')
        [Console]::Error.Write('stderr-last')
        exit 7
    }
    Start-Sleep -Milliseconds 50
}
exit 8
'@
        $encoded=[Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes($probe))
        $worker=Start-SessionWorkerProcess @('-NoProfile','-NonInteractive','-EncodedCommand',$encoded) @{
            OPENSAL_PROBE_OUT=$outPath; OPENSAL_PROBE_ERR=$errPath
        }
        $timedOut=Wait-SessionWorkerOutput $worker $outPath $errPath 15000
        $outLines=@(Get-Content -LiteralPath $outPath)
        $errLines=@(Get-Content -LiteralPath $errPath)
        if ($timedOut -or $worker.ExitCode -ne 7 -or $outLines.Count -ne 2 -or $errLines.Count -ne 2 -or
            ($outLines -join '|') -cne 'stdout-first|stdout-last' -or
            ($errLines -join '|') -cne 'stderr-first|stderr-last') {
            throw 'Shared session live worker output regression.'
        }
    }
    finally {
        if ($null -ne $worker) {
            if (-not $worker.HasExited) { $worker.Kill(); $null=$worker.WaitForExit(10000) }
            $worker.Dispose()
        }
        [IO.Directory]::Delete($checkRoot,$true)
    }
    Write-Host 'PASS: live stdout/stderr, final lines and original worker exit code.'
}

function Test-SessionResultReporting {
    # Use the actual result writer, in a local scope with an owned temp file.
    $sessionReport = [IO.Path]::GetTempFileName()
    try {
        $sessionHead = 'self-check'
        $sessionDirty = @()
        $sessionPlan = @('pass','fail','blocked')
        $sessionResults = [Collections.Generic.List[object]]::new()
        $sessionStarts = [Collections.Generic.List[object]]::new()
        $sessionWatch = [Diagnostics.Stopwatch]::StartNew()
        $sessionFailure = ''
        $originalProcessId = $PID
        Add-SessionResult 'pass' PASS '' 12 12345 'pass.log'
        Add-SessionResult 'fail' FAIL 'synthetic failure' 34 12345 'fail.log'
        Add-SessionResult 'blocked' BLOCKED 'synthetic prerequisite' 0
        $report = Get-Content -LiteralPath $sessionReport -Raw | ConvertFrom-Json
        if ($PID -ne $originalProcessId -or $report.PlanEntries -ne 3 -or
            $report.Passed -ne 1 -or $report.Failed -ne 1 -or $report.Blocked -ne 1 -or
            @($report.Results).Count -ne 3 -or $report.Results[0].ProcessId -ne 12345 -or
            $report.Results[0].DurationMs -ne 12 -or $report.Results[0].Log -cne 'pass.log' -or
            $report.Results[1].Status -cne 'FAIL' -or $report.Results[1].ProcessId -ne 12345 -or
            $report.Results[1].Detail -cne 'synthetic failure' -or
            $report.Results[2].Status -cne 'BLOCKED' -or $report.Results[2].ProcessId -ne 0) {
            throw 'Shared session result reporting regression.'
        }
    }
    finally {
        [IO.File]::Delete($sessionReport)
    }
    Write-Host 'PASS: session result reporting, JSON counters and process identities (synthetic cases).'
}

if ($sessionSet.Contains('--check')) {
    # The adapter's main script parses independently of its dot-sourced
    # Renamer helpers. Reject syntax errors in those files before GUI input.
    foreach ($caseFile in @('Renamer-HostCases.ps1','Renamer-TreeCases.ps1','Renamer-AdvancedCases.ps1')) {
        $helperTokens=$null
        $helperErrors=$null
        $null=[System.Management.Automation.Language.Parser]::ParseFile(
            (Join-Path $sessionDriverRoot $caseFile),[ref]$helperTokens,[ref]$helperErrors)
        if (@($helperErrors).Count -ne 0) { throw "Renamer helper parse failure: $caseFile - $($helperErrors -join '; ')" }
    }
    Write-Host 'PASS: all Renamer helper scripts parse.'
    Test-SessionResultReporting
    Test-SessionWorkerOutput
    # Exercise both checkout styles independently of the current script EOL.
    foreach ($eol in @("`n", "`r`n")) {
        $actual = Replace-SessionLiteral "before`nold`nanchor`nafter" ("old"+$eol+"anchor") ("new"+$eol+"anchor")
        if ($actual -cne "before`nnew`nanchor`nafter") { throw 'Shared session literal EOL regression.' }
        foreach ($invalid in @('missing', "old${eol}anchor")) {
            $rejected = $false
            try { $null = Replace-SessionLiteral "old`nanchor`nold`nanchor" $invalid 'replacement' }
            catch {
                if ($_.Exception.Message -notlike 'Shared session adapter anchor missing or ambiguous*') { throw }
                $rejected = $true
            }
            if (-not $rejected) { throw 'Shared session literal accepted a missing or ambiguous anchor.' }
        }
    }
    Write-Host 'PASS: literal replacement with LF/CRLF and missing/ambiguous anchors.'
    $null=Get-SessionDriver
    $renamer=@(Get-ValidatedCases RenamerHostCase)
    $seven=@(Get-ValidatedCases SevenZipHostCase)
    $zip=@(Get-ValidatedCases ZipHostMutation)
    if ($renamer.Count -ne 124 -or $seven.Count -ne 25 -or $zip.Count -ne 11) { throw 'Pinned GUI matrix count mismatch.' }
    Write-Host "PASS: adapter parses; Renamer=$($renamer.Count), 7-Zip=$($seven.Count), ZIP mutations=$($zip.Count)"
    # Exercise the actual public plan path, not a copy of the selection logic.
    # -and and -or have equal precedence in PowerShell; both explicit flags
    # previously produced only Debug. No GUI process is started by --list.
    $variantChecks=@(
        @{Options=@('--test-gui-renamer'); Modes=@('Release')}
        @{Options=@('--test-gui-renamer','--debug'); Modes=@('Debug')}
        @{Options=@('--test-gui-renamer','--release'); Modes=@('Release')}
        @{Options=@('--test-gui-renamer','--debug','--release'); Modes=@('Release','Debug')}
        @{Options=@('--test-gui-renamer','--release','--debug'); Modes=@('Release','Debug')}
        @{Options=@('--test-all'); Modes=@('Release','Debug')}
        @{Options=@('--test-all','--debug'); Modes=@('Debug')}
        @{Options=@('--test-all','--release'); Modes=@('Release')}
        @{Options=@('--test-all','--debug','--release'); Modes=@('Release','Debug')}
    )
    foreach ($variantCheck in $variantChecks) {
        $options=$variantCheck.Options
        $lines=@(& (Join-Path $PSHOME 'pwsh.exe') -NoProfile -NonInteractive -File $sessionScript @options --list)
        if ($LASTEXITCODE -ne 0) { throw "Session plan failed: $($options -join ' ')" }
        $actual=@($lines | Where-Object { $_ -match '^PLANNED: (Release|Debug) Renamer ' })
        $expected=@(foreach ($variant in $variantCheck.Modes) {
            foreach ($name in $renamer) { "PLANNED: $variant Renamer $name" }
        })
        if (($actual -join "`n") -cne ($expected -join "`n")) {
            throw "Session Renamer variant plan mismatch: $($options -join ' '); expected $($expected.Count), got $($actual.Count)"
        }
    }
    Write-Host 'PASS: actual session plan selects exact Renamer cases for default, single and dual variants, including --test-all.'
    exit 0
}
$sessionModes=if (($sessionSet.Contains('--debug') -and $sessionSet.Contains('--release')) -or
    ($sessionSet.Contains('--test-all') -and -not $sessionSet.Contains('--debug') -and -not $sessionSet.Contains('--release'))) {
    @('Release','Debug')
} elseif ($sessionSet.Contains('--debug')) { @('Debug') } else { @('Release') }
$sessionPlan=[Collections.Generic.List[object]]::new()
function Add-SessionCase([string]$Mode,[string]$Name,[hashtable]$Parameters,[string]$Blocked='') {
    $sessionPlan.Add([pscustomobject]@{Mode=$Mode;Name=$Name;Parameters=$Parameters;Blocked=$Blocked})
}
foreach ($mode in $sessionModes) {
    foreach ($option in $sessionSingles.Keys) {
        if ($sessionSet.Contains($option)) {
            $params=@{}
            if ($sessionSingles[$option]) { $params[$sessionSingles[$option]]=$true }
            Add-SessionCase $mode "$mode $option" $params
        }
    }
    if ($sessionSet.Contains('--test-gui-unicode-open')) {
        foreach ($case in @(Get-ValidatedCases UnicodeOpenCase)) { Add-SessionCase $mode "$mode --test-gui-unicode-open $case" @{UnicodeOpenCase=$case} }
    }
    if ($sessionSet.Contains('--test-gui-zip-host') -or $sessionSet.Contains('--test-gui-zip-unicode-tree')) {
        foreach ($case in @(Get-ValidatedCases ZipHostEncryption)) {
            if ($sessionSet.Contains('--test-gui-zip-host') -or $case -ceq 'UnicodeTree') { Add-SessionCase $mode "$mode ZIP Deflate $case" @{ZipHostEncryption=$case} }
        }
    }
    if ($sessionSet.Contains('--test-gui-zip-mutation') -or $sessionSet.Contains('--test-gui-zip-unicode-delete') -or
        $sessionSet.Contains('--test-gui-zip-unicode-create') -or $sessionSet.Contains('--test-gui-zip-unicode-create-long-target') -or
        $sessionSet.Contains('--test-gui-zip-unicode-create-long-source') -or $sessionSet.Contains('--test-gui-zip-unicode-create-cancel') -or
        $sessionSet.Contains('--test-gui-zip-unicode-create-collision') -or $sessionSet.Contains('--test-gui-zip-unicode-add')) {
        foreach ($case in @(Get-ValidatedCases ZipHostMutation)) {
            # The positive W-Add gate is executable on explicit selection.
            if ($case -ceq 'UnicodeAdd' -and -not $sessionSet.Contains('--test-gui-zip-unicode-add')) { continue }
            if ($sessionSet.Contains('--test-gui-zip-mutation') -or $case -ceq 'UnicodeAdd' -or
                ($case -ceq 'UnicodeDelete' -and $sessionSet.Contains('--test-gui-zip-unicode-delete')) -or
                ($case -ceq 'UnicodeCreate' -and $sessionSet.Contains('--test-gui-zip-unicode-create')) -or
                ($case -ceq 'UnicodeCreateLongTarget' -and $sessionSet.Contains('--test-gui-zip-unicode-create-long-target')) -or
                ($case -ceq 'UnicodeCreateLongSource' -and $sessionSet.Contains('--test-gui-zip-unicode-create-long-source')) -or
                ($case -ceq 'UnicodeCreateCancel' -and $sessionSet.Contains('--test-gui-zip-unicode-create-cancel')) -or
                ($case -ceq 'UnicodeCreateCollision' -and $sessionSet.Contains('--test-gui-zip-unicode-create-collision'))) {
                Add-SessionCase $mode "$mode ZIP $case" @{ZipHostEncryption='None';ZipHostMutation=$case}
            }
        }
    }
    if ($sessionSet.Contains('--test-gui-7zip-host') -or $sessionSet.Contains('--test-gui-7zip-resolved-recovery')) {
        foreach ($case in @(Get-ValidatedCases SevenZipHostCase)) {
            if ($sessionSet.Contains('--test-gui-7zip-host') -or $case -clike 'ResolvedRecovery*') {
                Add-SessionCase $mode "$mode 7-Zip $case" @{ZipHostEncryption='None';SevenZipHostCase=$case}
            }
        }
    }
    if ($sessionSet.Contains('--test-gui-renamer')) {
        foreach ($case in @(Get-ValidatedCases RenamerHostCase)) { Add-SessionCase $mode "$mode Renamer $case" @{RenamerHostCase=$case} }
    }
    if ($sessionSet.Contains('--test-recycle-restore')) {
        Add-SessionCase $mode "$mode Recycle restore short file" @{ShortUnicodeRecycleOnly=$true;VerifyRecycleRestore=$true}
        foreach ($case in @('RecycleFile','RecycleDirectory','Legacy Find RecycleRestore')) {
            Add-SessionCase $mode "$mode $case" @{} 'Isolated startup configuration required'
        }
    }
    foreach ($option in $sessionBlocked.Keys) {
        if ($sessionSet.Contains($option)) { Add-SessionCase $mode "$mode $option (group)" @{} $sessionBlocked[$option] }
    }
}
if ($sessionPlan.Count -eq 0) { throw 'No GUI tests selected.' }
if ($sessionSet.Contains('--list')) {
    $null=Get-SessionDriver
    foreach ($case in $sessionPlan) {
        if ($case.Blocked) { Write-Host "BLOCKED: $($case.Name) - $($case.Blocked)" }
        else { Write-Host "PLANNED: $($case.Name)" }
    }
    Write-Host "Plan: $($sessionPlan.Count) entries; blocked groups are not individual test counts."
    exit 0
}

if (-not $IsWindows -or [Threading.Thread]::CurrentThread.GetApartmentState() -ne 'STA' -or
    -not [Environment]::UserInteractive) { throw 'Run in an unlocked interactive Windows desktop: pwsh -Sta -NoProfile -File manage-gui-session.ps1 ...' }
$null=Get-SessionDriver
Initialize-SessionNative
. (Join-Path $sessionRepo 'tools/release/Gui-FocusDiagnostics.ps1')
if (@(Get-Process salamand -ErrorAction SilentlyContinue).Count -ne 0) {
    throw 'Close all existing Salamander instances; no foreign process will be attached or terminated.'
}
$sessionSevenZip=''
if (@($sessionPlan | Where-Object { $_.Parameters.ContainsKey('ZipHostEncryption') }).Count -gt 0) {
    $cmd=Get-Command 7z.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($cmd) { $sessionSevenZip=$cmd.Source }
    else {
        foreach ($candidate in @((Join-Path ([Environment]::GetFolderPath('ProgramFiles')) '7-Zip\7z.exe'),
            (Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) '7-Zip\7z.exe'))) {
            if ([IO.File]::Exists($candidate)) { $sessionSevenZip=$candidate; break }
        }
    }
}
$sessionId=[guid]::NewGuid().ToString('N')
$sessionRoot=Join-Path ([IO.Path]::GetTempPath()) ('OpenSal-Shared-'+$sessionId)
$sessionLogs=Join-Path $sessionRepo ('.Build\logs\gui-session-'+(Get-Date -Format 'yyyyMMdd-HHmmss')+'-'+$sessionId.Substring(0,8))
$null=[IO.Directory]::CreateDirectory($sessionRoot)
$null=[IO.Directory]::CreateDirectory($sessionLogs)
$sessionReport=Join-Path $sessionLogs 'results.json'
$sessionFocusLog=Join-Path $sessionLogs 'focus-registry.log'
$sessionResults=[Collections.Generic.List[object]]::new()
$sessionStarts=[Collections.Generic.List[object]]::new()
$sessionApp=$null
$sessionWorker=$null
$sessionClipboard=$null
$sessionFailure=''
$sessionIndex=0
$sessionHead=& git -C $sessionRepo rev-parse HEAD
if ($LASTEXITCODE -ne 0) { throw 'Cannot read source HEAD.' }
$sessionDirty=@(& git -C $sessionRepo status --porcelain --untracked-files=no)
if ($LASTEXITCODE -ne 0) { throw 'Cannot read working-tree status.' }
$sessionOwnerProcess=[Diagnostics.Process]::GetCurrentProcess()
function Stop-OwnedSession($App) {
    if ($null -eq $App) { return }
    # The retained Process object belongs to Start-Process below. Never
    # resolve or kill by image name or by an unverified external PID.
    $App.Refresh()
    if (-not $App.HasExited) {
        $App.Kill()
        if (-not $App.WaitForExit(10000)) { throw "Owned Salamander PID $($App.Id) did not exit." }
    }
    $App.Dispose()
}
function Get-SessionHealth($App) {
    $App.Refresh()
    if ($App.HasExited) { return 'Exited' }
    $state=[OpenSalSharedSession]::State([uint32]$App.Id)
    if ($state -eq 'Hung') {
        Start-Sleep -Seconds 5
        $App.Refresh()
        if ($App.HasExited) { return 'Exited' }
        $state=[OpenSalSharedSession]::State([uint32]$App.Id)
        if ($state -eq 'Hung') { return 'Hung' }
    }
    return $state
}

try {
    Add-Type -Path (Join-Path $sessionDriverRoot 'Clipboard-Snapshot.cs')
    $sessionClipboard=[SalamanderClipboardSnapshot]::Capture()
    foreach ($mode in $sessionModes) {
        $sessionModeCases=@($sessionPlan | Where-Object Mode -eq $mode)
        $sessionExe=Join-Path $sessionRepo ".Build\salamander\${mode}_x64\salamand.exe"
        $sessionModeBlock=''
        $sessionRestartReason='Initial'
        $sessionBinaryHash=''
        if ([IO.File]::Exists($sessionExe)) { $sessionBinaryHash=(Get-FileHash -LiteralPath $sessionExe -Algorithm SHA256).Hash }
        foreach ($case in $sessionModeCases) {
            $sessionIndex++
            Write-Host ""
            Write-Host "=== SESSION CASE $sessionIndex/$($sessionPlan.Count) - $($case.Name) ===" -ForegroundColor Green
            $caseBlock=$case.Blocked
            if (-not $caseBlock -and $sessionModeBlock) { $caseBlock=$sessionModeBlock }
            if (-not $caseBlock -and -not $sessionBinaryHash) { $caseBlock="Missing built binary: $sessionExe" }
            if (-not $caseBlock -and $case.Parameters.ContainsKey('ZipHostEncryption') -and -not $sessionSevenZip) { $caseBlock='7z.exe not available' }
            if ($caseBlock) { Add-SessionResult $case.Name BLOCKED $caseBlock 0; continue }
            $focusHostId = if ($null -eq $sessionApp) { 0 } else { $sessionApp.Id }
            Write-GuiFocusDiagnostic -Runner session -Case $case.Name -Phase before -HostProcessId $focusHostId -LogPath $sessionFocusLog
            if ($null -eq $sessionApp) {
                if (@(Get-Process salamand -ErrorAction SilentlyContinue).Count -ne 0) { throw 'Foreign Salamander appeared before launch.' }
                $sessionGeneration=Join-Path $sessionRoot ([guid]::NewGuid().ToString('N'))
                $sessionLeft=Join-Path $sessionGeneration 'left'
                $sessionRight=Join-Path $sessionGeneration 'right'
                $sessionTemp=Join-Path $sessionGeneration 'temp'
                foreach ($dir in @($sessionLeft,$sessionRight,$sessionTemp)) { $null=[IO.Directory]::CreateDirectory($dir) }
                if ($sessionTemp.Length -ge 240) { throw 'Session TEMP path too long.' }
                $sessionStartupWatch=[Diagnostics.Stopwatch]::StartNew()
                $sessionStartupArgs='-l "{0}" -r "{1}" -p 2' -f $sessionLeft,$sessionRight
                $sessionApp=Start-Process -FilePath $sessionExe -ArgumentList $sessionStartupArgs -WorkingDirectory (Split-Path -Parent $sessionExe) -Environment @{TEMP=$sessionTemp;TMP=$sessionTemp} -PassThru
                # Retain this Process handle before any later worker launch.
                $null=$sessionApp.Handle
                $sessionStarts.Add([pscustomobject]@{Mode=$mode;Pid=$sessionApp.Id;Reason=$sessionRestartReason;BinarySha256=$sessionBinaryHash;StartUtc=$sessionApp.StartTime.ToUniversalTime().ToString('o')})
                Write-Host "SALAMANDER START: $mode PID $($sessionApp.Id), reason=$sessionRestartReason"
                Write-SessionReport
            }
            $sessionCasePid=$sessionApp.Id
            Write-GuiFocusDiagnostic -Runner session -Case $case.Name -Phase before-worker -HostProcessId $sessionCasePid -LogPath $sessionFocusLog
            $sessionCaseClock=[Diagnostics.Stopwatch]::StartNew()
            $sessionCaseBase=Join-Path $sessionLogs ('case-{0:D3}' -f $sessionIndex)
            $sessionManifest=$sessionCaseBase+'.input.json'
            $sessionWorkerResult=$sessionCaseBase+'.worker.json'
            $sessionOut=$sessionCaseBase+'.log'
            $sessionErr=$sessionCaseBase+'.stderr.log'
            $sessionParams=@{}+$case.Parameters
            if ($sessionParams.ContainsKey('ZipHostEncryption')) { $sessionParams['ZipHostSevenZip']=$sessionSevenZip }
            $sessionToken=[guid]::NewGuid().ToString('N')
            [pscustomobject]@{Pid=$sessionCasePid;StartTicks=$sessionApp.StartTime.ToUniversalTime().Ticks;Exe=$sessionExe;
                OwnerPid=$sessionOwnerProcess.Id;OwnerTicks=$sessionOwnerProcess.StartTime.ToUniversalTime().Ticks;
                Left=$sessionLeft;Right=$sessionRight;ProcessTemp=$sessionTemp;Parameters=$sessionParams;
                Token=$sessionToken;Result=$sessionWorkerResult} |
                ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $sessionManifest -Encoding utf8
            $sessionWorkerArgs=@('-Sta','-NoProfile','-NonInteractive','-File',$sessionScript,'--internal-worker',$sessionManifest)
            $sessionWorker=Start-SessionWorkerProcess $sessionWorkerArgs @{OPENSAL_SHARED_SESSION_TOKEN=$sessionToken}
            $sessionWorkerTimedOut=Wait-SessionWorkerOutput $sessionWorker $sessionOut $sessionErr
            $sessionWorkerCode=$sessionWorker.ExitCode
            $sessionWorker.Dispose()
            $sessionWorker=$null
            $sessionResult=$null
            if ([IO.File]::Exists($sessionWorkerResult)) { $sessionResult=Get-Content -LiteralPath $sessionWorkerResult -Raw | ConvertFrom-Json }
            $sessionHealth=Get-SessionHealth $sessionApp
            $sessionStatus='FAIL'
            $sessionDetail=if ($sessionWorkerTimedOut) {'Worker watchdog timeout'} elseif ($null -eq $sessionResult) {"No worker result (exit $sessionWorkerCode)"} else {[string]$sessionResult.Error}
            if (-not $sessionWorkerTimedOut -and $sessionWorkerCode -eq 0 -and $null -ne $sessionResult -and
                $sessionResult.Passed -and $sessionResult.ResetOk -and $sessionHealth -eq 'Ready') {
                $sessionStatus='PASS'; $sessionDetail=''
            }
            if ($sessionHealth -in 'Exited','Hung') {
                $sessionDetail=("$sessionDetail; host $sessionHealth").Trim('; ')
                # Retain failed-case evidence. Restore the original clipboard
                # before allowing a new host, including watchdog failure.
                $sessionClipboard.Restore()
                Stop-OwnedSession $sessionApp
                $sessionApp=$null
                $sessionRestartReason=$sessionHealth
            }
            elseif ($sessionHealth -ne 'Ready' -or $sessionWorkerTimedOut -or $null -eq $sessionResult -or -not $sessionResult.ResetOk) {
                $sessionModeBlock="Previous case did not establish safe reusable state ($sessionHealth); no restart of a responsive/unknown host"
                $sessionDetail=("$sessionDetail; $sessionModeBlock").Trim('; ')
            }
            Write-GuiFocusDiagnostic -Runner session -Case $case.Name -Phase after -HostProcessId $sessionCasePid -LogPath $sessionFocusLog
            Add-SessionResult $case.Name $sessionStatus $sessionDetail $sessionCaseClock.ElapsedMilliseconds $sessionCasePid $sessionOut
        }
        # End of variant, not a recovery restart. Debug and Release are
        # different executables and cannot run in the same process.
        Stop-OwnedSession $sessionApp
        $sessionApp=$null
        Write-GuiFocusDiagnostic -Runner session -Case $mode -Phase variant-cleanup -LogPath $sessionFocusLog
    }
}
catch {
    $sessionFailure=$_.Exception.Message
    Write-Warning "Session failed: $sessionFailure"
}
finally {
    if ($null -ne $sessionWorker) {
        try { Stop-OwnedSession $sessionWorker }
        catch { $sessionFailure += '; Worker cleanup: '+$_.Exception.Message }
    }
    if ($null -ne $sessionApp) {
        try { Stop-OwnedSession $sessionApp }
        catch { $sessionFailure += '; Host cleanup: '+$_.Exception.Message }
    }
    if ($null -ne $sessionClipboard) {
        try { $sessionClipboard.Restore() }
        catch { $sessionFailure += '; Clipboard restoration: '+$_.Exception.Message }
        finally { $sessionClipboard.Dispose() }
    }
    $finishedNames=@($sessionResults | ForEach-Object Name)
    foreach ($case in $sessionPlan) {
        if ($case.Name -notin $finishedNames) {
            $sessionResults.Add([pscustomobject]@{Name=$case.Name;Status='BLOCKED';Detail='Session aborted before this case';DurationMs=0;ProcessId=0;Log=''})
        }
    }
    # Session directories include process TEMP and are retained on any
    # failure/block to preserve diagnostics. Existing case cleanup is intact.
    if (-not $sessionFailure -and @($sessionResults | Where-Object Status -ne 'PASS').Count -eq 0) {
        try { [IO.Directory]::Delete($sessionRoot,$true) }
        catch { $sessionFailure='Session TEMP cleanup failed: '+$_.Exception.Message }
    } else { Write-Host "Session diagnostics retained: $sessionRoot" }
    $sessionWatch.Stop()
    Write-GuiFocusDiagnostic -Runner session -Case 'session' -Phase final-cleanup -LogPath $sessionFocusLog
    Write-SessionReport
    Write-Host "JSON: $sessionReport"
    Write-Host "Starts: $($sessionStarts.Count); PASS: $(@($sessionResults | Where-Object Status -eq 'PASS').Count); FAIL: $(@($sessionResults | Where-Object Status -eq 'FAIL').Count); BLOCKED: $(@($sessionResults | Where-Object Status -eq 'BLOCKED').Count)"
    $elapsed = $sessionWatch.Elapsed
    # Match the regular manager; total hours must not wrap at midnight.
    Write-Host ('Gesamtlaufzeit: {0:00}:{1:00}:{2:00}.{3:000}' -f
        [long][Math]::Floor($elapsed.TotalHours), $elapsed.Minutes,
        $elapsed.Seconds, $elapsed.Milliseconds)
}
if ($sessionFailure -or @($sessionResults | Where-Object Status -ne 'PASS').Count -ne 0) { exit 1 }
exit 0

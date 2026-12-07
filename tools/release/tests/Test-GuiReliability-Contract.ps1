#requires -Version 7.4
# Regression contract for repeatable isolated-vs-preconditioned GUI comparisons.
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$repository = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..\..')).ProviderPath
$driver = [IO.File]::ReadAllText(
    (Join-Path $repository 'tools\release\tests\Test-SalamanderGui-LongPaths.ps1'))
$runnerPath = Join-Path $repository 'tools\release\tests\Invoke-GuiReliability.ps1'
if (-not (Test-Path -LiteralPath $runnerPath -PathType Leaf)) {
    throw 'A/B GUI reliability runner must exist.'
}
$runner = [IO.File]::ReadAllText($runnerPath)
$manager = [IO.File]::ReadAllText(
    (Join-Path $repository 'tools\Manage-Salamander.ps1'))

# Arrange: an empty clipboard is a valid starting state, different from a
# failure to read the clipboard. Tests must not leave their own data there.
# Act/Assert: both captured states have explicit, guarded restoration paths.
if ($driver -notmatch '\$clipboardSnapshotValid\s*=\s*\$false' -or
    $driver -notmatch '\$clipboardSnapshotValid\s*=\s*\$true' -or
    $driver -notmatch '(?s)if \(\$clipboardSnapshotValid\s+-and.*?Clipboard\]::Clear\(' -or
    $driver -notmatch 'Clipboard\]::SetDataObject\(\$oldClipboard, \$true\)') {
    throw 'GUI test must restore the originally empty or populated clipboard, without clearing on failed snapshot.'
}

# Arrange: two scenarios must use the same GUI mode, test binary, and test
# handler. The preconditioned scenario adds the same test groups that precede
# GUI tests in --test-all. A missing/failed process guard cannot be ignored.
foreach ($literal in @('--test-gui-temp-delete', '--test-plugin-exports',
        '--test-pictview', '--test-pictview-window', '--test', '--release',
        '--debug', 'CaptureHangDump', 'OPENSAL_GUI_CAPTURE_HANG_DUMP',
        'ExitCode', 'Get-Process salamand', 'Iterations', 'Summary',
        'StartupAttempts', 'BeforeClipboardAttempts', 'HangPhase')) {
    if (-not $runner.Contains($literal)) {
        throw "GUI A/B comparison is missing a mandatory reliability contract: $literal"
    }
}
# Live-output contract: the long prelude must not be hidden by a
# file-only Set-Content pipeline. A streamed duplicate goes to both console
# and per-scenario log, while the original native exit code remains checked.
if ($runner -notmatch '(?s)&\s*\$manage\s+@options\s+2>&1\s*\|\s*Tee-Object\s+-FilePath\s+\$log\s*\|\s*Out-Host' -or
    $runner -match '(?s)&\s*\$manage\s+@options\s+2>&1\s*\|\s*Set-Content' -or
    $runner -notmatch '\$exitCode\s*=\s*\$LASTEXITCODE') {
    throw 'A/B prelude output must stream to console and log without masking the management exit code.'
}
Write-Host 'PASS: A/B prelude output is visible live and still captured in its log.'

if (-not $manager.Contains("'--diagnose-gui'") -or
    -not $manager.Contains('Invoke-GuiReliability.ps1') -or
    -not $manager.Contains('OPENSAL_MANAGE_SKIP_CLIPBOARD') -or
    -not $runner.Contains('OPENSAL_MANAGE_SKIP_CLIPBOARD') -or
    -not $runner.Contains('Get-FileHash') -or
    $runner -notmatch '(?s)try\s*\{.*?finally\s*\{' -or
    $runner -notmatch 'ExitCode\s*-ne\s*0' -or
    $runner -notmatch 'Exit\s+1') {
    throw 'Comparison must propagate failures and restore temporary environment overrides.'
}
# Reject conflicting management options before invoking builds or tests.
$diagnoseGuard = $manager.IndexOf("if (`$requestedSet.Contains('--diagnose-gui'))", [StringComparison]::Ordinal)
$firstTestAction = $manager.IndexOf("if (`$requestedSet.Contains('--test')) { Run-Tests }", [StringComparison]::Ordinal)
if ($diagnoseGuard -lt 0 -or $firstTestAction -lt 0 -or
    $diagnoseGuard -ge $firstTestAction) {
    throw 'Diagnostic mode validation must run before any build or test action.'
}
# Arrange: PowerShell 7.7 warns about the obsolete Export-Csv switch,
# while the default CSV format in PowerShell 7.4+ already omits type info.
# Act/Assert: keep CSV export but avoid a warning in successful test runs.
if ($runner -notmatch '(?m)\|\s*Export-Csv\s+-LiteralPath\s+\$summary\b' -or
    $runner -match '(?i)Export-Csv[^\r\n]*-NoTypeInformation\b') {
    throw 'GUI A/B CSV export must omit obsolete -NoTypeInformation while retaining Summary.csv.'
}
Write-Host 'PASS: A/B CSV export avoids obsolete PowerShell 7.7 parameters.'

# The F8 manager action now builds an isolated binary. Pinning the former
# production path silently certified the wrong executable (or blocked a clean checkout).
$isolatedRunner = [IO.File]::ReadAllText(
    (Join-Path $repository 'tools\release\tests\Invoke-IsolatedLongPaths.ps1'))
$builderCall = 'Build-IsolatedGuiTest.ps1'') -Configuration $Configuration -OutputName ''isolated-long-paths'''
if (-not $isolatedRunner.Contains($builderCall) -or
    -not $runner.Contains($builderCall) -or
    $runner.Contains('D:\Build\OpenSal') -or
    -not $runner.Contains("'.Build\logs\gui-reliability'")) {
    throw 'A/B must pin the same isolated binary the F8 runner builds, and use checkout-local logs.'
}
$childCall = $runner.IndexOf('& $manage @options', [StringComparison]::Ordinal)
$preHash = $runner.IndexOf('$currentHash = (Get-FileHash', [StringComparison]::Ordinal)
$postHash = $runner.IndexOf('$binaryUnchanged = (Test-Path', [StringComparison]::Ordinal)
$record = $runner.IndexOf('BinaryUnchanged = $binaryUnchanged', [StringComparison]::Ordinal)
if ($preHash -lt 0 -or $childCall -le $preHash -or $postHash -le $childCall -or
    $record -le $postHash -or -not $runner.Contains('-or -not $_.BinaryUnchanged')) {
    throw 'A/B must check the pinned executable before and after each run and reject changed binaries.'
}
Write-Host 'PASS: A/B pins the actual isolated F8 executable before and after each child run.'

Write-Host 'PASS: GUI A/B comparison keeps the mode constant, reports failures and restores the clipboard.'

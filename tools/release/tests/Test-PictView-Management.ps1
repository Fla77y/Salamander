#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
# Static contracts ensure the local runner and manage CLI cannot drift apart.

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\..'))
$manager = Join-Path $root 'tools\Manage-Salamander.ps1'
$runner = Join-Path $root 'tools\release\tests\Invoke-PictViewTests.ps1'
$hostScriptPath = Join-Path $root 'tools\release\tests\Test-PictView-Host.ps1'

foreach ($path in @($manager, $runner, $hostScriptPath)) {
    # Arrange: parse the exact files that manage.cmd runs.
    $errors = $null
    $tokens = $null
    # Act
    $ast = [Management.Automation.Language.Parser]::ParseFile(
        $path, [ref]$tokens, [ref]$errors)
    # Assert: tests must fail for syntax errors instead of reporting success.
    if ($errors.Count -gt 0 -or -not $ast) {
        throw "PowerShell parse failure in $path : $($errors -join '; ')"
    }
}

# Selection must only commit an accepted automatic SDK-103 candidate.
# The W dispatch must continue specifically after a missing optional export.
$viewerDispatch = Get-Content -LiteralPath (Join-Path $root 'src\fileswn5.cpp') -Raw
$legacySelection = [regex]::Match($viewerDispatch,
    '(?s)BOOL ViewFileInt\(.*?if \(viewer == NULL\)(?<body>.*?)if \(viewer != NULL\)\s*\{\s*//')
$wideSelection = [regex]::Match($viewerDispatch,
    '(?sm)^static void ViewWideDiskFile\([^;]*?\)\s*\{.*?TryCanViewFileW\(.*?if \(status != ERROR_SUCCESS\)(?<body>.*?)if \(!canView\)')

$selectionFailures = @()
if (-not $legacySelection.Success -or $legacySelection.Groups['body'].Value -notmatch
    'if \(!plugin->CanViewFile\(name\)\)\s*continue;[^\r\n]*\s*(?:\}\s*else\s*TRACE_E\([^\r\n]*\);\s*\}\s*)?viewer\s*=\s*candidate;\s*break;') {
    $selectionFailures += 'An automatically selected legacy viewer must pass CanViewFile before selection is committed.'
}
if (-not $wideSelection.Success -or $wideSelection.Groups['body'].Value -notmatch
    'if \(status == ERROR_PROC_NOT_FOUND\)\s*continue;[^\r\n]*\s*break;') {
    $selectionFailures += 'Automatic Unicode viewer selection must continue after a missing optional export.'
}
if ($selectionFailures.Count -gt 0) { throw ($selectionFailures -join [Environment]::NewLine) }
Write-Host 'PASS: viewer dispatch commits accepted legacy candidates and continues after absent Unicode exports.'

$managerText = Get-Content -LiteralPath $manager -Raw
$runnerText = Get-Content -LiteralPath $runner -Raw
$requiredManager = @(
    "'--test-pictview'",
    "'--test-pictview-window'",
    'Invoke-PictViewTests.ps1',
    '-InteractiveWindowTests',
    "'--test-pictview-host'",
    'Test-PictView-Host.ps1'
)
foreach ($required in $requiredManager) {
    if (-not $managerText.Contains($required)) {
        throw "manage.ps1 integration lacks required entry: $required"
    }
}

$requiredTests = @(
    'pictview_wic_decode.cpp',
    'pictview_wic_formats.cpp',
    'pictview_wic_presenter.cpp',
    'pictview_wic_viewer_path.cpp',
    'pictview_wic_transforms.cpp',
    'pictview_wic_writer.cpp',
    'pictview_wic_clipboard.cpp',
    'pictview_wic_window.cpp'
)
foreach ($test in $requiredTests) {
    # Arrange: each native test must be present in the runner and source tree.
    $path = Join-Path $root ('tools\tests\' + $test)
    # Act
    $isRegistered = $runnerText.Contains($test)
    # Assert
    if (-not $isRegistered -or -not (Test-Path -LiteralPath $path -PathType Leaf)) {
        throw "Local runner missing native regression: $test"
    }
}
# Prevent PictView from advertising an extension without an executable
# decoder test. Check that the advertised viewer and thumbnail extensions
# are precisely the extensions in the native codec regression.
$pluginSource = Get-Content -LiteralPath (Join-Path $root 'src\plugins\pictview\pictview.cpp') -Raw
$formatsSource = Get-Content -LiteralPath (Join-Path $root 'tools\tests\pictview_wic_formats.cpp') -Raw
$viewer = [regex]::Match($pluginSource, 'AddViewer\("(?<extensions>\*\.[^"]+)", FALSE\)')
$thumbnails = [regex]::Match($pluginSource, 'SetThumbnailLoader\("(?<extensions>\*\.[^"]+)"\)')
if (-not $viewer.Success -or -not $thumbnails.Success) {
    throw 'PictView WIC viewer or thumbnail format registration was not found.'
}
$viewExtensions = @($viewer.Groups['extensions'].Value -split ';' | ForEach-Object {
    $match = [regex]::Match($_, '^\*\.([a-z0-9]+)$')
    if (-not $match.Success) { throw "Invalid PictView extension: $_" }
    $match.Groups[1].Value
})
$thumbExtensions = @($thumbnails.Groups['extensions'].Value -split ';' | ForEach-Object {
    $match = [regex]::Match($_, '^\*\.([a-z0-9]+)$')
    if (-not $match.Success) { throw "Invalid thumbnail extension: $_" }
    $match.Groups[1].Value
})
$testedExtensions = @([regex]::Matches($formatsSource, '(?m)^\s*\{L"(?<extension>[a-z0-9]+)",') |
    ForEach-Object { $_.Groups['extension'].Value })
$viewSorted = @($viewExtensions | Sort-Object)
$thumbSorted = @($thumbExtensions | Sort-Object)
$testedSorted = @($testedExtensions | Sort-Object)
if ($viewExtensions.Count -eq 0 -or
    @($viewExtensions | Select-Object -Unique).Count -ne $viewExtensions.Count -or
    @($testedExtensions | Select-Object -Unique).Count -ne $testedExtensions.Count -or
    ($viewSorted -join ';') -cne ($thumbSorted -join ';') -or
    ($viewSorted -join ';') -cne ($testedSorted -join ';')) {
    throw ('PictView advertised WIC format coverage differs from native tests: ' +
           "Viewer=$($viewSorted -join ','); Thumbnail=$($thumbSorted -join ','); " +
           "Tests=$($testedSorted -join ',')")
}
Write-Host "PASS: PictView WIC codec regressions cover all $($testedExtensions.Count) advertised extensions."

# Format acceptance must also reject damaged input, invalid arguments and
# out-of-range frames without leaking the prior decode or frame count.
foreach ($required in @(
    'TestDecodeFailuresAreAtomic',
    'TestInvalidFrameDoesNotReturnPixels',
    'TestAnimatedGifFrameNavigation',
    'second animated GIF frame has green pixels',
    'truncated WIC image',
    'missing WIC image',
    'invalid WIC filename',
    'out-of-range WIC frame',
    'ReadFixtureBytes(file, before)',
    'ReadFixtureBytes(file, after)',
    'before == after'
)) {
    if (-not $formatsSource.Contains($required)) {
        throw "PictView native format matrix lacks fail-closed regression: $required"
    }
}


if ($runnerText -notmatch '/W4 /WX' -or
    $runnerText -notmatch "'x64','x86'" -or
    $runnerText -notmatch '\$LASTEXITCODE -ne 0' -or
    $runnerText -notmatch 'InteractiveWindowTests') {
    throw 'Native PictView runner must enforce MSVC warning-free build, both architectures and proper exit codes.'
}
# Ensure the ABI command also checks the production PictView SPL.
# Previously only four unrelated plug-ins had exact PE export verification.
$abiScript = Join-Path $root 'tools\release\tests\Test-PluginBinary-Contract.ps1'
$abiText = Get-Content -LiteralPath $abiScript -Raw
$pictviewDef = Join-Path $root 'src\plugins\pictview\pictview.def'
if (-not $abiText.Contains("'pictview'") -or
    -not (Test-Path -LiteralPath $pictviewDef -PathType Leaf)) {
    throw 'PictView x64 binary must be checked by the local plugin export ABI gate.'
}
$hostText = Get-Content -LiteralPath $hostScriptPath -Raw
# The host GUI is opt-in, but its embedded Win32 interop code must compile
# on every ordinary Windows CI invocation. Syntax-only parsing does not
# validate the C# here-string passed to Add-Type at runtime.
$hostInterop = [regex]::Match(
    $hostText, "(?s)Add-Type -TypeDefinition @'\r?\n(?<code>.*?)\r?\n'@")
if (-not $hostInterop.Success) {
    throw 'PictView host Win32 interop here-string was not found.'
}
Add-Type -TypeDefinition $hostInterop.Groups['code'].Value -ErrorAction Stop
# A rejected HWND must never activate or interact with another application.
if ([PictViewHostWindows]::TryActivateVerifiedWindow(
        [IntPtr]::Zero, [uint32]0, $true)) {
    throw 'PictView host foreground helper accepted a zero HWND/PID.'
}
foreach ($required in @('PictViewHostWindows', 'GetWindowThreadProcessId',
                       'OpenSalamander.PictView.WIC', 'pictview.spl',
                       "SendWait('{F3}')", 'Stop-Process -Id $process.Id',
                       '[IO.File]::ReadAllBytes($fixture)',
                       'GetGUIThreadInfo', 'GetDlgCtrlID', 'IsFileListFocused',
                       'GetInputFocusSummary', 'WM_ACTIVATE', 'Administrator',
                       'Get-PictViewHostFailureHint', 'PictView-HostDiagnostics.ps1',
                       'Test-owned windows', 'before sending F3',
                       'EnumChildWindows', 'GetDialogDetails',
                       'Error dialog after F3', 'exactly one isolated',
                       'TryActivateVerifiedWindow', 'AttachThreadInput',
                       'BringWindowToTop', 'GetCurrentThreadId',
                       'Focus-TestOwnedSalamander', 'useSharedInputFallback',
                       'GetForegroundOwnerSummary')) {
    if (-not $hostText.Contains($required)) {
        throw "PictView host smoke is missing safety contract: $required"
    }
}

# J-20261203-31: real full-suite failure in GetDialogDetails. The Win32
# EnumChildWindows return value is documented as unused; reject the erroneous
# conditional without weakening the exact classifiers below.
if ($hostText -match 'if\s*\(\s*!\s*EnumChildWindows\s*\(' -or
    -not $hostText.Contains('EnumChildWindows(window.Handle, callback, IntPtr.Zero);')) {
    throw 'Dialog observations must not treat EnumChildWindows BOOL as a success result.'
}

# J-20261203-33: the transcript contains one trailing ASCII space.
# Reproduce the actual GetDialogDetails concatenation for a blank caption
# and an empty child-text list, rather than a hand-trimmed diagnostic.
$emptyDialogDetails = '[' + '' + '] ' + [string]::Join(' | ', [string[]]@())
if ($emptyDialogDetails.Length -ne 3 -or
    -not [PictViewHostWindows]::IsUnpublishedStartupDialog(1, '', $emptyDialogDetails)) {
    throw 'The actual blank startup dialog representation must permit bounded read-only observation.'
}
# An unpublished single dialog allows only another bounded observation.
if (-not [PictViewHostWindows]::IsUnpublishedStartupDialog(1, '', '[]') -or
    -not [PictViewHostWindows]::IsUnpublishedStartupDialog(1, '', '') -or
    [PictViewHostWindows]::IsUnpublishedStartupDialog(0, '', '[]') -or
    [PictViewHostWindows]::IsUnpublishedStartupDialog(2, '', '[]') -or
    [PictViewHostWindows]::IsUnpublishedStartupDialog(2, '', $emptyDialogDetails) -or
    [PictViewHostWindows]::IsUnpublishedStartupDialog(1, 'Error', $emptyDialogDetails) -or
    [PictViewHostWindows]::IsUnpublishedStartupDialog(1, '', '[] [Static] Error ') -or
    [PictViewHostWindows]::IsUnpublishedStartupDialog(1, 'Error', '[]') -or
    [PictViewHostWindows]::IsUnpublishedStartupDialog(1, '', '[] [Static] Error') -or
    [PictViewHostWindows]::IsUnpublishedStartupDialog(1, '', '[] || [Error]')) {
    throw 'Unpublished startup classifier accepted a published or ambiguous dialog.'
}
$startupObservation = [regex]::Match($hostText,
    '(?s)if \(\$dialogs\.Count -eq 1 -and \[PictViewHostWindows\]::IsUnpublishedStartupDialog\(.*?return \$false\s*\}')
if (-not $startupObservation.Success -or $startupObservation.Value -match 'PostMessage|SendWait|Confirm.*Dialog') {
    throw 'Unpublished startup dialog must only be observed, never confirmed.'
}

# Reproduce the exact clean-profile startup dialog from the VM report.
$firstRunDialog = '[Open Salamander] [Static] Select one of the installed languages. | [Button] Get More &Languages... | [Button] &Refresh | [Button] About language version | [Static] Authors: | [Static] Web: | [Static] Comment: | [Static] English version | [Static] Help Directory: | [Static] ENGLISH | [Button] OK | [Button] &Exit'
if (-not [PictViewHostWindows]::IsEnglishFirstRunLanguageDialog($firstRunDialog)) {
    throw 'Observed English first-run dialog is not recognized.'
}
foreach ($invalid in @(
    '[Open Salamander] [Button] OK',
    $firstRunDialog.Replace('[Static] ENGLISH', '[Static] DEUTSCH'),
    ($firstRunDialog + ' || [Error] [Button] OK')
)) {
    if ([PictViewHostWindows]::IsEnglishFirstRunLanguageDialog($invalid)) {
        throw 'First-run dialog classifier accepted unknown or ambiguous dialog.'
    }
}
if ([PictViewHostWindows]::ConfirmEnglishFirstRunLanguageDialog([IntPtr]::Zero, [uint32]0)) {
    throw 'First-run dialog confirmation accepted invalid HWND/PID.'
}
foreach ($required in @('[switch]$AllowFirstRunLanguageSelection',
                       'ConfirmEnglishFirstRunLanguageDialog',
                       'SalamanderMainWindowVer25',
                       'normal first-run test process shutdown')) {
    if (-not $hostText.Contains($required)) { throw "Missing first-run safety contract: $required" }
}
Write-Host 'PASS: PictView first-run language dialog identity, opt-in and negative contracts.'

# Welcome is safe only when the actual controls prove a default-only start.
$welcome = '[Welcome to Open Salamander 5.2 (x64)] [Static] &Import old configuration | [Static] &Remove old configurations | [Button] &Start | [Button] &Exit'
if (-not [PictViewHostWindows]::IsCleanWelcomeDialog($welcome) -or
    -not [PictViewHostWindows]::IsCleanWelcomeState($false, 1, 0, 0)) {
    throw 'Observed clean Welcome state is not recognized.'
}
foreach ($invalid in @(
    '[Welcome to Open Salamander 5.2 (x64)] [Button] &Start',
    ($welcome + ' || [Error] [Button] OK'),
    $welcome.Replace('5.2 (x64)', '5.0 (x86)')
)) {
    if ([PictViewHostWindows]::IsCleanWelcomeDialog($invalid)) {
        throw 'Unknown or ambiguous Welcome dialog accepted.'
    }
}
if ([PictViewHostWindows]::IsCleanWelcomeState($true, 1, 0, 0) -or
    [PictViewHostWindows]::IsCleanWelcomeState($false, 2, 0, 0) -or
    [PictViewHostWindows]::IsCleanWelcomeState($false, 1, 1, 0) -or
    [PictViewHostWindows]::IsCleanWelcomeState($false, 1, -1, 0) -or
    [PictViewHostWindows]::IsCleanWelcomeState($false, 1, 0, 1) -or
    [PictViewHostWindows]::ConfirmCleanWelcomeDialog([IntPtr]::Zero, [uint32]0)) {
    throw 'Unsafe Welcome control state or HWND accepted.'
}
# Preserve every actual value in the refusal diagnostic, including CB_ERR.
$welcomeState = [PictViewHostWindows]::DescribeWelcomeState($true, 2, -1, 1)
if ($welcomeState -cne 'Welcome state: ImportEnabled=True; ImportCount=2; ImportSelection=-1; RemovalCount=1') {
    throw 'Welcome refusal diagnostic omitted or changed actual control values.'
}
Write-Host 'PASS: Welcome default-only start rejects old configs, ambiguous dialogs and invalid HWND.'

# Ensure the actual Save Copy encoder (not just suffix selection) is exercised
# for every format the WIC viewer offers for export.
$writerSource = Get-Content -LiteralPath (Join-Path $root 'tools\tests\pictview_wic_writer.cpp') -Raw
foreach ($required in @('TestAdditionalWicExportFormats',
    'ImageFileFormat::Bmp', 'ImageFileFormat::Jpeg',
    'ImageFileFormat::Tiff', 'ERROR_FILE_EXISTS',
    'DecodeFirstFrame')) {
    if (-not $writerSource.Contains($required)) {
        throw "PictView Save Copy lacks executable format regression: $required"
    }
}

# The real F3 host smoke is now included in the full suite and must exercise the
# common WIC formats through isolated GUI processes. No format may be skipped
# by successful native decoding alone.
foreach ($imageFormat in @('Bmp','Png','Jpeg','Gif','Tiff','Ico')) {
    if (-not $managerText.Contains("'$imageFormat'") -or
        -not $hostText.Contains("'$imageFormat'")) {
        throw "PictView opt-in F3 host acceptance omits $imageFormat."
    }
}
if (-not $hostText.Contains('[string]$ImageFormat') -or
    -not $hostText.Contains('$bitmap.Save($fixture, $imageCodec)') -or
    -not $hostText.Contains('[IO.File]::WriteAllBytes($fixture, $iconBytes)') -or
    -not $managerText.Contains('''-ImageFormat'', $imageFormat') -or
    -not $managerText.Contains('if ($requestedSet.Contains(''--test-pictview-host''))')) {
    throw 'PictView format host acceptance must use F3 with a real single-image fixture.'
}
Write-Host 'PASS: PictView F3 host smoke covers BMP, PNG, JPEG, GIF, TIFF and ICO.'

# The restored IDS_TITLE adds raster details after the complete display path.
$leaf = 'image-' + [char]0x6771 + [char]0x4eac + '-' + [char]::ConvertFromUtf32(0x1f600) + '.png'
$path = 'C:\Fixture\' + ('long-parent\' * 40) + $leaf
$details = ' (2 x 1 x 16777216 colors - 100%) - PictView'
$caption = $path + $details
if (-not [PictViewHostWindows]::HasSingleFrameCaption($caption, $path, 2, 1)) {
    throw 'The exact Unicode path in the restored PictView title must pass.'
}
foreach ($invalid in @(
    $path,
    ($leaf + $details),
    ($path.ToLowerInvariant() + $details),
    ($path.Replace($leaf, 'IMAGE~1.PNG') + $details),
    ($path.Substring(0, $path.Length - 1) + $details),
    ($path + ' extra' + $details),
    ($path + $details.Replace('2 x 1', '1 x 2'))
)) {
    if ([PictViewHostWindows]::HasSingleFrameCaption($invalid, $path, 2, 1)) {
        throw "The PictView caption contract accepted a different path or raster: $invalid"
    }
}
Write-Host 'PASS: PictView restores the formatted caption while checking the exact UTF-16 path.'

# The PR #8 'Test All' guard must not require the unavailable PVW32
# converter after the new WIC viewer passed a real in-host acceptance.
$runtimePath = Join-Path $root 'tools\release\Plugin-Runtime-Prerequisites.ps1'
$guiDriverPath = Join-Path $root 'tools\release\tests\Test-SalamanderGui-LongPaths.ps1'
$runtimeText = Get-Content -LiteralPath $runtimePath -Raw
$guiText = Get-Content -LiteralPath $guiDriverPath -Raw
if ($managerText -notmatch "--test-plugin-load" -or
    $managerText -notmatch "Get-MissingPictViewRuntimeFiles" -or
    $managerText -notmatch "Test-PictView-Host.ps1" -or
    $managerText -notmatch "-WicViewerVerified" -or
    -not $runtimeText.Contains('[switch]$WicViewerVerified') -or
    -not $guiText.Contains('[switch]$WicViewerVerified') -or
    $guiText -notmatch "Get-MissingPictViewRuntimeFiles") {
    throw 'PR8 plugin load gate must first verify the native WIC viewer in Salamander.'
}
# Regression: WaitForInputIdle only proves that a window can process input.
# The asynchronous startup/configuration phase applies -l/-r panel paths later.
# Never read a one-time title snapshot as proof of final navigation.
if (-not $hostText.Contains("'-l ""{0}"" -r ""{0}"" -p 2'") -or
    -not $hostText.Contains("Wait-For -Description 'Salamander command-line panel paths applied'") -or
    -not $hostText.Contains("[PictViewHostWindows]::GetWindowCaption(") -or
    $hostText.Contains('if ($main.Title -notmatch [regex]::Escape((Split-Path -Leaf $root)))')) {
    throw 'Host GUI test must wait for the configured active-panel path to be applied before F3.'
}
# The missing X8D variable is a deterministic regression fixture, not a
# real dependency and never an environment variable created by the tests.
$diagnosticFile = Join-Path $root 'tools\release\tests\PictView-HostDiagnostics.ps1'
$parseErrors = $null
$tokens = $null
$diagnosticAst = [Management.Automation.Language.Parser]::ParseFile(
    $diagnosticFile, [ref]$tokens, [ref]$parseErrors)
if (-not $diagnosticAst -or $parseErrors.Count -gt 0) {
    throw "PictView diagnostics script has syntax errors: $($parseErrors -join '; ')"
}
. $diagnosticFile

$externalViewerDialog = '[Error] [Static] Environment variable "X8D_BIN_TOOLS_PATH" was not found. | [Button] &Ignore | [Button] Cancel'
$externalHint = Get-PictViewHostFailureHint -DialogText $externalViewerDialog -PictViewResident $false
if (-not $externalHint.Contains('X8D_BIN_TOOLS_PATH') -or
    -not $externalHint.Contains('*.bmp') -or
    -not $externalHint.Contains('PictView') -or
    -not $externalHint.Contains('external Viewer') -or
    -not $externalHint.Contains('Do not create a placeholder')) {
    throw 'Missing external viewer variable must produce a precise non-mutating diagnosis.'
}
$internalHint = Get-PictViewHostFailureHint -ActualViewerClass "Salamander's Viewer Window"
if (-not $internalHint.Contains('internal text viewer') -or
    -not $internalHint.Contains('*.bmp') -or
    -not $internalHint.Contains('PictView') -or
    $internalHint.Contains('X8D_BIN_TOOLS_PATH')) {
    throw 'Internal viewer selection must fail with a specific PictView association diagnosis.'
}
if (-not $hostText.Contains('Salamander''s Viewer Window')) {
    throw 'Host GUI smoke must detect the actual internal viewer HWND without timeout.'
}
$genericHint = Get-PictViewHostFailureHint -DialogText '[Error] [Static] Unable to decode BMP' -PictViewResident $true
if ($genericHint.Contains('X8D_BIN_TOOLS_PATH') -or
    $genericHint.Contains('external Viewer') -or
    -not $genericHint.Contains('WIC viewer window')) {
    throw 'Unrelated WIC viewer failures must not be misdiagnosed as external viewer configuration.'
}
$unloadedHint = Get-PictViewHostFailureHint -DialogText '' -PictViewResident $false
if (-not $unloadedHint.Contains('PictView SPL is not resident')) {
    throw 'Unloaded PictView requires an explicit non-committal diagnostic.'
}
Write-Host 'PASS: manage and local PictView MSVC test registry/AST contracts.'

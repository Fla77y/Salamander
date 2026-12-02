#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
[CmdletBinding()]
param([ValidateSet('Debug','Release')][string]$Configuration = 'Release')
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
if ($env:OPENSAL_RECURSIVE_TEST_DRIVE -notmatch '^[A-Za-z]$') {
    throw 'Set OPENSAL_RECURSIVE_TEST_DRIVE to the explicitly authorized second NTFS drive letter (without colon).'
}
if (@(Get-Process salamand -ErrorAction SilentlyContinue).Count -ne 0) {
    throw 'Close all existing Salamander instances; this runner never kills them.'
}
$binary = & (Join-Path $PSScriptRoot 'Build-IsolatedGuiTest.ps1') -Configuration $Configuration -OutputName 'isolated-long-paths'
& pwsh -Sta -NoProfile -File (Join-Path $PSScriptRoot 'Test-SalamanderGui-LongPaths.ps1') -SalamanderExe $binary -IsolatedConfiguration -CrossVolumeRecursiveRefusal
if ($LASTEXITCODE -ne 0) { throw "Cross-volume recursive F6 refusal $Configuration failed." }
if (@(Get-Process salamand -ErrorAction SilentlyContinue).Count -ne 0) {
    throw 'Salamander process still running after recursive F6 safety test.'
}

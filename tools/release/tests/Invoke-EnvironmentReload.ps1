#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
[CmdletBinding()]
param([Parameter(Mandatory)][ValidateSet('Debug','Release')][string]$Configuration)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
if (-not $IsWindows -or -not [Environment]::UserInteractive) {
    throw 'Environment reload requires an interactive Windows desktop.'
}
if (@(Get-Process salamand -ErrorAction SilentlyContinue).Count -ne 0) {
    throw 'Close existing Salamander instances before the isolated environment test.'
}
$repository = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..\..')).ProviderPath
$head = & git -C $repository rev-parse HEAD
if ($LASTEXITCODE -ne 0 -or $head -cnotmatch '^[0-9a-f]{40}$') { throw 'Cannot identify source HEAD.' }
$binary = & (Join-Path $PSScriptRoot 'Build-IsolatedGuiTest.ps1') -Configuration $Configuration -OutputName isolated-long-paths
Write-Host "Environment reload: $Configuration x64; HEAD=$head; binary=$binary; SHA256=$((Get-FileHash -LiteralPath $binary -Algorithm SHA256).Hash)"
$nonce = [guid]::NewGuid().ToString('N')
$values = [ordered]@{}
$values['OPENSAL_RELOAD_PROBE_ID'] = $nonce
$values["OPENSAL_RELOAD_$($nonce)_VALUE"] = '東京-😀'
$values["OPENSAL_RELOAD_$($nonce)_大阪_🦎"] = 'Größe-🦎'
$values["ZZZ_OPENSAL_RELOAD_$nonce"] = 'ascii-control'
$previous = @{}
foreach ($name in $values.Keys) { $previous[$name] = [Environment]::GetEnvironmentVariable($name) }
try {
    foreach ($name in $values.Keys) { [Environment]::SetEnvironmentVariable($name,$values[$name],'Process') }
    & (Join-Path $PSHOME 'pwsh.exe') -Sta -NoProfile -NonInteractive -File (Join-Path $PSScriptRoot 'Test-SalamanderGui-LongPaths.ps1') -SalamanderExe $binary -IsolatedConfiguration -EnvironmentReloadOnly
    if ($LASTEXITCODE -ne 0) { throw "Environment reload $Configuration x64 failed (exit $LASTEXITCODE)." }
    if (@(Get-Process salamand -ErrorAction SilentlyContinue).Count -ne 0) { throw 'Salamander still running after environment test.' }
}
finally {
    foreach ($name in $values.Keys) { [Environment]::SetEnvironmentVariable($name,$previous[$name],'Process') }
}

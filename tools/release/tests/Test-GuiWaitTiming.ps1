#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '..\Gui-WaitTiming.ps1')
$root = Join-Path ([IO.Path]::GetTempPath()) ('OpenSal-GuiTiming-' + [guid]::NewGuid().ToString('N'))
try {
    $debug = Get-GuiTimingDirectory -Root $root -Identity 'Debug|UnicodePath'
    $release = Get-GuiTimingDirectory -Root $root -Identity 'Release|UnicodePath'
    if ($debug -eq $release -or (Get-GuiWaitBudgetSeconds -Directory $debug) -ne 25) {
        throw 'Missing history must use the bootstrap budget; test variants must be separate.'
    }
    $null = Write-GuiTimingRecord -Directory $debug -Record @{
        SchemaVersion=1; Passed=$false; DefaultWaitMaxMs=90000; DurationMs=95000
    }
    if ((Get-GuiWaitBudgetSeconds -Directory $debug) -ne 25) {
        throw 'A failed test must not calibrate a timeout.'
    }
    $null = Write-GuiTimingRecord -Directory $debug -Record @{
        SchemaVersion=1; Passed=$true; DefaultWaitMaxMs=300; DurationMs=6000
    }
    if ((Get-GuiWaitBudgetSeconds -Directory $debug) -ne 5) { throw 'Five-second floor missing.' }
    $null = Write-GuiTimingRecord -Directory $debug -Record @{
        SchemaVersion=1; Passed=$true; DefaultWaitMaxMs=5100; DurationMs=12000
    }
    $null = Write-GuiTimingRecord -Directory $debug -Record @{
        SchemaVersion=1; Passed=$true; DefaultWaitMaxMs=1000; DurationMs=2000
    }
    Set-Content -LiteralPath (Join-Path $debug 'corrupt.json') -Value '{invalid' -Encoding utf8
    $null = Write-GuiTimingRecord -Directory $debug -Record @{
        SchemaVersion=1; Passed='false'; DefaultWaitMaxMs=120000; DurationMs=120000
    }
    if ((Get-GuiWaitBudgetSeconds -Directory $debug) -ne 11 -or
        (Get-GuiTimingMaximumMs -Directory $debug -Metric DurationMs) -ne 12000 -or
        (Get-GuiWaitBudgetSeconds -Directory $release) -ne 25) {
        throw 'Calibration must retain the successful maximum, ignore corrupt/failed runs, and isolate variants.'
    }
    $null = Write-GuiTimingRecord -Directory $debug -Record @{
        SchemaVersion=1; Passed=$true; DefaultWaitMaxMs=100000; DurationMs=130000
    }
    if ((Get-GuiWaitBudgetSeconds -Directory $debug) -ne 120) { throw 'Existing upper bound missing.' }
    Write-Host 'PASS: GUI timing bootstrap, floor, doubled successful high-water mark, ceiling and failed-record isolation.'
}
finally {
    if ([IO.Directory]::Exists($root)) { [IO.Directory]::Delete($root, $true) }
}

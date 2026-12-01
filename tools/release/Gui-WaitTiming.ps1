#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
# Local, append-only GUI timing history. No test result or deadline is
# learned from a failed, skipped or interrupted run.

function Get-GuiTimingDirectory {
    param([Parameter(Mandatory)][string]$Root,
          [Parameter(Mandatory)][string]$Identity)
    $hash = [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData(
        [Text.Encoding]::UTF8.GetBytes($Identity)))
    return (Join-Path $Root $hash)
}

function Write-GuiTimingRecord {
    param([Parameter(Mandatory)][string]$Directory,
          [Parameter(Mandatory)]$Record)
    [void][IO.Directory]::CreateDirectory($Directory)
    $id = [guid]::NewGuid().ToString('N')
    $temp = Join-Path $Directory ($id + '.tmp')
    $path = Join-Path $Directory ($id + '.json')
    try {
        $json = $Record | ConvertTo-Json -Depth 6
        [IO.File]::WriteAllText($temp, $json, [Text.UTF8Encoding]::new($false))
        [IO.File]::Move($temp, $path)
    }
    finally {
        if ([IO.File]::Exists($temp)) { [IO.File]::Delete($temp) }
    }
    return $path
}

function Get-GuiTimingMaximumMs {
    param([Parameter(Mandatory)][string]$Directory,
          [ValidateSet('DefaultWaitMaxMs','DurationMs')][string]$Metric)
    [long]$maximum = 0
    if (-not [IO.Directory]::Exists($Directory)) { return $maximum }
    foreach ($file in Get-ChildItem -LiteralPath $Directory -Filter '*.json' -File) {
        try {
            $record = Get-Content -LiteralPath $file.FullName -Raw | ConvertFrom-Json -AsHashtable
            if ($record -isnot [System.Collections.IDictionary] -or
                $record['SchemaVersion'] -ne 1 -or $record['Passed'] -isnot [bool] -or
                -not $record['Passed']) { continue }
            $value = $record[$Metric]
            if (($value -is [int] -or $value -is [long]) -and $value -gt $maximum) {
                $maximum = $value
            }
        }
        catch {
            Write-Verbose "Ignoring unreadable GUI timing record: $($file.Name)"
        }
    }
    return $maximum
}

function Get-GuiWaitBudgetSeconds {
    param([Parameter(Mandatory)][string]$Directory,
          [ValidateRange(5,120)][int]$FallbackSeconds = 25)
    $maximum = Get-GuiTimingMaximumMs -Directory $Directory -Metric DefaultWaitMaxMs
    if ($maximum -le 0) { return $FallbackSeconds }
    # The longest measured default wait, plus 100% headroom; round up.
    # A five-second floor avoids extremely short deadlines on fast machines.
    # Explicit longer operation/startup budgets are never recalibrated here.
    return [int][Math]::Min(120, [Math]::Max(5, [Math]::Ceiling($maximum / 500.0)))
}

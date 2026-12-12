#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
# Read-only observation of the normal 5.2 profile. Never record arbitrary
# registry data, command-line text, window titles, or user paths.
function Get-GuiFocusRegistryState {
    $key = $null
    try {
        if (-not $IsWindows) { return 'unsupported' }
        $key = [Microsoft.Win32.Registry]::CurrentUser.OpenSubKey(
            'Software\Open Salamander\5.2\Configuration', $false)
        if ($null -eq $key) { return 'missing-key' }
        $values = foreach ($name in @('Command Line','Command Line Focused')) {
            $value = $key.GetValue($name, $null)
            if ($null -eq $value) { 'missing' }
            elseif ($key.GetValueKind($name) -eq [Microsoft.Win32.RegistryValueKind]::DWord -and
                    $value -in @(0,1)) { [string]$value }
            else { 'invalid' }
        }
        return ('visible={0} focused={1}' -f $values[0], $values[1])
    }
    catch {
        # Observation failure must never replace a functional test result.
        return ('unavailable:' + $_.Exception.GetType().Name)
    }
    finally {
        if ($null -ne $key) { $key.Dispose() }
    }
}

function Write-GuiFocusDiagnostic {
    param(
        [Parameter(Mandatory)][string]$Runner,
        [Parameter(Mandatory)][string]$Case,
        [Parameter(Mandatory)][string]$Phase,
        [int]$HostProcessId = 0,
        [string]$LogPath
    )
    $line = 'FOCUS-REGISTRY utc={0} runner={1} runnerPid={2} hostPid={3} phase={4} case="{5}" {6}' -f
        [DateTime]::UtcNow.ToString('o'), $Runner, $PID, $HostProcessId, $Phase, $Case,
        (Get-GuiFocusRegistryState)
    # Write-Host does not alter the success stream or native exit code.
    Write-Host $line
    if ($LogPath) {
        try {
            [IO.File]::AppendAllText($LogPath, $line + [Environment]::NewLine)
        }
        catch {
            Write-Warning ('Focus diagnostic log unavailable: ' + $_.Exception.GetType().Name) -WarningAction Continue
        }
    }
}

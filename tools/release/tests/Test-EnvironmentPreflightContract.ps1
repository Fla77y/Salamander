#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot '..\Test-EnvironmentPreflight.ps1')

# Mock environment operations; no machine/user variables, drives, EFS keys,
# files, prompts or installed plugins are changed by this self-test.
$state = @{ Process = $null; User = $null; Writes = @(); Prompts = 0; Creates = 0; Approve = $true; Candidate = 'valid' }
$argsForSetting = @{
    Name = 'OPENSAL_PREFLIGHT_CONTRACT'
    Validate = { param($v) $v -ceq 'valid' }
    Configure = { $state.Creates++; $state.Candidate }
    Question = 'synthetic'
    ReadSetting = { param($key,$scope) $state[$scope] }
    WriteSetting = { param($key,$value,$scope) $state[$scope] = $value; $state.Writes += $scope }
    Confirm = { param($message) $state.Prompts++; $state.Approve }
}
function Assert-Contract {
    param([bool]$Condition,[string]$Message)
    if (-not $Condition) { throw $Message }
}

# Fresh, missing configuration is created only after consent and persisted
# for both current execution and future invocations.
$value = Resolve-TestEnvironmentSetting @argsForSetting 3>$null
Assert-Contract ($value -ceq 'valid' -and $state.Prompts -eq 1 -and $state.Creates -eq 1 -and
    ($state.Writes -join ',') -ceq 'User,Process') 'Fresh configuration did not create and persist exactly once.'
# Configured values need no new prompt or write. Reopened shells import user values.
$state.Writes = @()
$null = Resolve-TestEnvironmentSetting @argsForSetting
Assert-Contract ($state.Prompts -eq 1 -and $state.Creates -eq 1 -and $state.Writes.Count -eq 0) 'Valid process setting was modified.'
$state.Process = $null
$null = Resolve-TestEnvironmentSetting @argsForSetting
Assert-Contract (($state.Writes -join ',') -ceq 'Process' -and $state.Prompts -eq 1 -and $state.Creates -eq 1) 'Saved setting not restored without prompt.'
# Invalid process overrides saved user value; rejection must preserve both.
$state.Process = 'invalid'
$state.Approve = $false
$state.Writes = @()
$caught = $false
try { $null = Resolve-TestEnvironmentSetting @argsForSetting 3>$null }
catch { if ($_.Exception.Message -notmatch 'abgebrochen') { throw }; $caught = $true }
Assert-Contract ($caught -and $state.Process -ceq 'invalid' -and $state.User -ceq 'valid' -and
    $state.Creates -eq 1 -and $state.Writes.Count -eq 0) 'Declined setup modified configuration.'
# A failed or invalid provisioning must never persist an unusable setting.
$state.Approve = $true
$state.Candidate = 'still invalid'
$caught = $false
try { $null = Resolve-TestEnvironmentSetting @argsForSetting 3>$null }
catch { if ($_.Exception.Message -notmatch 'nach Einrichtung ungültig') { throw }; $caught = $true }
Assert-Contract ($caught -and $state.Writes.Count -eq 0) 'Invalid replacement was persisted.'
$state.Candidate = 'valid'
$null = Resolve-TestEnvironmentSetting @argsForSetting 3>$null
Assert-Contract ($state.Process -ceq 'valid' -and ($state.Writes -join ',') -ceq 'User,Process') 'Invalid process value was not repaired.'

function New-SyntheticVolume {
    param($Letter,$Id,$Fs,$Type,$Free)
    [pscustomobject]@{ DriveLetter=$Letter; UniqueId=$Id; FileSystem=$Fs; DriveType=$Type; SizeRemaining=$Free }
}
$volumes = @(
    (New-SyntheticVolume C source NTFS Fixed 1GB)
    (New-SyntheticVolume D ntfs NTFS Fixed 1GB)
    (New-SyntheticVolume E exfat exFAT Removable 1GB)
    (New-SyntheticVolume F fat FAT32 Removable 1GB)
    (New-SyntheticVolume G source NTFS Fixed 1GB)
    (New-SyntheticVolume H small NTFS Fixed 1MB)
    (New-SyntheticVolume I network NTFS Network 1GB)
    (New-SyntheticVolume J '' NTFS Fixed 1GB)
)
$ntfs = @(Get-TestVolumeCandidates -Volumes $volumes -SourceId 'source' -FileSystems @('NTFS'))
$ads = @(Get-TestVolumeCandidates -Volumes $volumes -SourceId 'source' -FileSystems @('exFAT','FAT32'))
Assert-Contract (($ntfs.DriveLetter -join ',') -ceq 'D' -and ($ads.DriveLetter -join ',') -ceq 'E,F') 'Volume selector offered unsafe, same-volume or unsuitable candidates.'
Assert-Contract (@(Get-TestVolumeCandidates -Volumes @($volumes[0]) -SourceId 'source' -FileSystems @('NTFS')).Count -eq 0) 'Single-volume machine was accepted as two-volume setup.'

# Regression for the standard-run failure before the native transfer.
# Only this child scope replaces the import routine. Restore the process
# setting in finally; no user configuration, directories or volumes change.
& {
    $name = 'OPENSAL_CROSS_VOLUME_TEST_DIR'
    $savedProcess = [Environment]::GetEnvironmentVariable($name, 'Process')
    $fixture = @{ Imported = $null }
    function Import-TestEnvironmentSettings {
        if ([string]::IsNullOrEmpty($env:OPENSAL_CROSS_VOLUME_TEST_DIR)) {
            [Environment]::SetEnvironmentVariable($name, $fixture.Imported, 'Process')
        }
    }
    function Get-Volume { throw 'Standard directory preflight must not require Get-Volume.' }
    $requested = [System.Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    [void]$requested.Add('--test')
    try {
        # Missing optional setting and an existing directory remain accepted.
        [Environment]::SetEnvironmentVariable($name, $null, 'Process')
        Initialize-SalamanderTestEnvironment -RequestedSet $requested
        [Environment]::SetEnvironmentVariable($name, $PSScriptRoot, 'Process')
        Initialize-SalamanderTestEnvironment -RequestedSet $requested

        $missing = Join-Path $PSScriptRoot ([guid]::NewGuid().ToString('N'))
        $file = Join-Path $PSScriptRoot 'Test-EnvironmentPreflightContract.ps1'
        Assert-Contract (-not [IO.Directory]::Exists($missing) -and [IO.File]::Exists($file)) 'Invalid-path fixtures are not valid.'
        foreach ($candidate in @($missing, $file)) {
            [Environment]::SetEnvironmentVariable($name, $candidate, 'Process')
            $caught = $false
            try { Initialize-SalamanderTestEnvironment -RequestedSet $requested }
            catch {
                if ($_.Exception.Message -notmatch 'OPENSAL_CROSS_VOLUME_TEST_DIR.*kein erreichbares Verzeichnis') { throw }
                $caught = $true
            }
            Assert-Contract $caught 'Standard preflight accepted a configured missing or non-directory target.'
            Assert-Contract ($env:OPENSAL_CROSS_VOLUME_TEST_DIR -ceq $candidate) 'Standard preflight modified an invalid setting.'
        }

        # Simulate the saved setting imported into a fresh process.
        [Environment]::SetEnvironmentVariable($name, $null, 'Process')
        $fixture.Imported = $missing
        $caught = $false
        try { Initialize-SalamanderTestEnvironment -RequestedSet $requested }
        catch {
            if ($_.Exception.Message -notmatch 'OPENSAL_CROSS_VOLUME_TEST_DIR.*kein erreichbares Verzeichnis') { throw }
            $caught = $true
        }
        Assert-Contract ($caught -and $env:OPENSAL_CROSS_VOLUME_TEST_DIR -ceq $missing) 'Imported stale standard target was not rejected.'
    }
    finally { [Environment]::SetEnvironmentVariable($name, $savedProcess, 'Process') }
}
Write-Host 'PASS: standard preflight accepts absent and existing targets, rejects missing/file/imported stale targets without provisioning.'

if ($IsWindows) {
    & {
        . (Join-Path $PSScriptRoot 'CrossVolume-AdsGuiCase.ps1')
        function Get-Volume { throw [UnauthorizedAccessException]::new('Storage CIM provider unavailable') }

        # Read the real system volume without provisioning or writing to it.
        $drive = [IO.Path]::GetPathRoot([Environment]::SystemDirectory).Substring(0,1)
        $volume = Get-AdsFixtureVolume -Drive $drive
        $expected = [IO.DriveInfo]::new($drive)
        Assert-Contract ($volume.DriveLetter -eq $drive -and $volume.FileSystem -eq $expected.DriveFormat -and
            $volume.UniqueId -match '^\\\\\?\\Volume\{[0-9a-f-]{36}\}\\$') 'GUI drive probe requires a real volume GUID and filesystem.'
        Assert-Contract (-not (Test-TestDrive -Drive $drive -SourceId $volume.UniqueId -FileSystems @($volume.FileSystem))) (
            'Manager must reject the source volume as a transfer target.')
        if ($volume.SizeRemaining -ge 32MB) {
            Assert-Contract (Test-TestDrive -Drive $drive -SourceId 'unrelated-volume' -FileSystems @($volume.FileSystem)) (
                'Manager must validate an authorized local test drive without Storage CIM.')
        }
        Write-Host 'PASS: cross-volume preflight shares an unprivileged Win32 volume identity.'
    }
}

$manager = [IO.File]::ReadAllText((Join-Path $PSScriptRoot '..\..\Manage-Salamander.ps1'))
$setup = $manager.IndexOf('Initialize-SalamanderTestEnvironment -RequestedSet $requestedSet',[StringComparison]::Ordinal)
$plan = $manager.IndexOf('Start-TestPlanning',[StringComparison]::Ordinal)
Assert-Contract ($setup -ge 0 -and $plan -gt $setup) 'Environment setup must precede the actual test plan.'
Write-Host 'PASS: fresh/saved/stale environment, consent/decline, invalid configuration, volume filters and pre-plan ordering.'

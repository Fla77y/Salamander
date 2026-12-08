#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
<#
.SYNOPSIS
    Smoke-test Release x64 Inno Setup installation and uninstallation.
.DESCRIPTION
    Executes the trusted Release installer on a disposable CI runner, using
    a GUID-scoped directory under TEMP. VerifyStartMenuShortcut additionally
    checks the test account's Release shortcut. The clean Windows 11 VM
    acceptance still covers application and plugin behavior.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$InstallerPath,
    [string]$PortableDirectory,
    [switch]$VerifyStartMenuShortcut,
    [ValidateRange(10, 300)][int]$TimeoutSeconds = 180
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (-not $IsWindows) {
    throw 'Release installer smoke requires Windows.'
}
# PowerShell's current location can differ from Environment.CurrentDirectory.
$resolvedInstallerPath = Resolve-Path -LiteralPath $InstallerPath -ErrorAction Stop
if ($resolvedInstallerPath.Provider.Name -ne 'FileSystem') {
    throw 'InstallerPath must designate a file-system path.'
}
$installer = $resolvedInstallerPath.ProviderPath
if (-not (Test-Path -LiteralPath $installer -PathType Leaf)) {
    throw "Release installer missing: $installer"
}
if (-not [Environment]::Is64BitOperatingSystem) {
    throw 'Release installer smoke requires x64 Windows.'
}

. (Join-Path $PSScriptRoot '..\Package-Helpers.ps1')
if (-not [string]::IsNullOrWhiteSpace($PortableDirectory)) {
    & (Join-Path $PSScriptRoot 'Test-PortableManifest.ps1') -ExtractedDirectory $PortableDirectory -RequireReleasePayload
}

# Inno identifies the per-user registration by AppId, independently of /DIR.
# The configured Release AppId must be unused in this disposable account.
$uninstallKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\{B977E157-51E1-4138-86F5-0A42853AA44B}_is1'
if (Test-Path -LiteralPath $uninstallKey) {
    throw 'The test account already has an Open Salamander Release installation. Use a disposable account without that registration.'
}

$startMenuShortcut = $null
if ($VerifyStartMenuShortcut) {
    $programs = [Environment]::GetFolderPath([Environment+SpecialFolder]::Programs)
    if ([string]::IsNullOrWhiteSpace($programs)) {
        throw 'Current test account has no Start menu Programs directory.'
    }
    $startMenuShortcut = Join-Path $programs 'Open Salamander Release x64.lnk'
    if (Test-Path -LiteralPath $startMenuShortcut) {
        throw 'Current test account already has an Open Salamander Release Start menu shortcut.'
    }
}

# Keep all paths under a new, test-owned root; never attempt to uninstall a
# developer's installed Salamander or reuse an existing installation folder.
$root = Join-Path ([IO.Path]::GetTempPath()) ('OpenSal-SetupSmoke-' + [Guid]::NewGuid().ToString('N'))
$target = Join-Path $root 'application'
[void][IO.Directory]::CreateDirectory($root)

function Invoke-BoundedSetup {
    param(
        [Parameter(Mandatory)][string]$Executable,
        [Parameter(Mandatory)][string[]]$Arguments,
        [Parameter(Mandatory)][string]$Description
    )
    $process = Start-Process -FilePath $Executable -ArgumentList $Arguments -WorkingDirectory $root -PassThru -ErrorAction Stop
    try {
        if (-not $process.WaitForExit($TimeoutSeconds * 1000)) {
            # Only kill the exact process tree started by this smoke.
            $process.Kill($true)
            throw "$Description exceeded $TimeoutSeconds seconds."
        }
        if ($process.ExitCode -ne 0) {
            throw "$Description failed with exit code $($process.ExitCode)."
        }
    }
    finally {
        $process.Dispose()
    }
}

function Assert-ReleaseStartMenuShortcut {
    param([string]$Path, [string]$InstallDirectory)
    $item = Get-Item -LiteralPath $Path -Force -ErrorAction Stop
    if ($item.PSIsContainer -or $item.Attributes.HasFlag([IO.FileAttributes]::ReparsePoint)) {
        throw 'The installed Start menu shortcut is not a regular file.'
    }
    $shell = New-Object -ComObject WScript.Shell
    $shortcut = $null
    try {
        $shortcut = $shell.CreateShortcut($item.FullName)
        $expectedExe = Join-Path $InstallDirectory 'salamand.exe'
        if (-not [string]::Equals($shortcut.TargetPath, $expectedExe, [StringComparison]::OrdinalIgnoreCase) -or
            -not [string]::Equals($shortcut.WorkingDirectory.TrimEnd('\'), $InstallDirectory,
                                 [StringComparison]::OrdinalIgnoreCase) -or
            -not [string]::IsNullOrEmpty($shortcut.Arguments)) {
            throw 'Release Start menu shortcut does not launch the test-owned application from its install directory.'
        }
    }
    finally {
        if ($null -ne $shortcut) { [void][Runtime.InteropServices.Marshal]::ReleaseComObject($shortcut) }
        [void][Runtime.InteropServices.Marshal]::ReleaseComObject($shell)
    }
}

$uninstallAttempted = $false
try {
    $installLog = Join-Path $root 'setup.log'
    $installArguments = @('/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART',
                          '/TASKS="!desktopicon"', ('/DIR="' + $target + '"'),
                          ('/LOG="' + $installLog + '"'))
    if (-not $VerifyStartMenuShortcut) { $installArguments += '/NOICONS' }
    Invoke-BoundedSetup -Executable $installer -Arguments $installArguments -Description 'Release Setup'

    $registeredLocation = Get-ItemPropertyValue -LiteralPath $uninstallKey -Name InstallLocation -ErrorAction Stop
    if (-not ($registeredLocation -is [string]) -or [string]::IsNullOrWhiteSpace($registeredLocation) -or
        -not [IO.Path]::IsPathFullyQualified($registeredLocation) -or
        -not [string]::Equals([IO.Path]::GetFullPath($registeredLocation).TrimEnd('\'), $target,
                             [StringComparison]::OrdinalIgnoreCase)) {
        throw 'Release Setup registered a different installation directory.'
    }

    foreach ($required in @('salamand.exe',
                             'help\english\salamand.chm',
                             'plugins\pictview\pictview.spl',
                             'plugins\pictview\lang\english.slg',
                             'plugins\pictview\exif.dll')) {
        if (-not (Test-Path -LiteralPath (Join-Path $target $required) -PathType Leaf)) {
            throw "Installed Release distribution is missing $required"
        }
    }

    Assert-ReleasePayload -Root $target -ManifestState Present -Installed

    # A successful setup must install every portable payload file, not just
    # a small set of required EXEs and plugins. This comparison is read-only.
    if (-not [string]::IsNullOrWhiteSpace($PortableDirectory)) {
        & (Join-Path $PSScriptRoot 'Test-InstalledPayload.ps1') `
            -PortableDirectory $PortableDirectory -InstalledDirectory $target
    }
    if ($VerifyStartMenuShortcut) {
        Assert-ReleaseStartMenuShortcut -Path $startMenuShortcut -InstallDirectory $target
    }

    $uninstallers = @(Get-ChildItem -LiteralPath $target -File -Filter 'unins*.exe')
    if ($uninstallers.Count -ne 1) {
        throw "Expected one Inno Setup uninstaller under test-owned directory; found $($uninstallers.Count)."
    }

    # Create an untracked document after validating the installed inventory.
    # The uninstaller must remove every installed entry and leave it intact.
    $userDataName = 'user-document-' + [Guid]::NewGuid().ToString('N') + '.txt'
    $userData = Join-Path $target $userDataName
    [IO.File]::WriteAllText($userData, 'Disposable document created after installation.')
    $userDataHash = (Get-FileHash -LiteralPath $userData -Algorithm SHA256).Hash
    $uninstallCheck = @{ Root = $target; UserDataName = $userDataName; UserDataHash = $userDataHash }
    $uninstallLog = Join-Path $root 'uninstall.log'
    $uninstallArguments = @('/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART',
                            ('/LOG="' + $uninstallLog + '"'))
    $uninstallAttempted = $true
    Invoke-BoundedSetup -Executable $uninstallers[0].FullName -Arguments $uninstallArguments -Description 'Release uninstaller'

    $deadline = [DateTime]::UtcNow.AddSeconds(15)
    do {
        $remaining = @(Get-ReleaseUninstallRemainder @uninstallCheck)
        $stillRegistered = Test-Path -LiteralPath $uninstallKey
        $shortcutRemains = $VerifyStartMenuShortcut -and (Test-Path -LiteralPath $startMenuShortcut)
        if ($remaining.Count -eq 0 -and -not $stillRegistered -and -not $shortcutRemains) { break }
        if ([DateTime]::UtcNow -ge $deadline) {
            if ($stillRegistered) { throw 'Release uninstaller left its Add/Remove Programs entry.' }
            if ($shortcutRemains) { throw 'Release uninstaller left its Start menu shortcut.' }
            throw ('Release uninstaller left installed entries: ' + ($remaining -join ', '))
        }
        Start-Sleep -Milliseconds 200
    } while ($true)
    Write-Host 'PASS: Release x64 setup installed the exact payload and uninstall left only the unchanged user test file.'
}
finally {
    # Even when payload assertions fail after setup, Inno's uninstall state
    # must be removed through its own test-owned uninstaller (not by deleting
    # only the files). Never target an existing user's application.
    if (-not $uninstallAttempted -and (Test-Path -LiteralPath $target -PathType Container)) {
        $cleanupUninstallers = @(Get-ChildItem -LiteralPath $target -File -Filter 'unins*.exe' -ErrorAction SilentlyContinue)
        if ($cleanupUninstallers.Count -eq 1) {
            $cleanupUninstaller = $cleanupUninstallers[0]
            try {
                Invoke-BoundedSetup -Executable $cleanupUninstaller.FullName -Arguments @('/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART') -Description 'Post-failure cleanup uninstaller'
            }
            catch {
                Write-Warning ("Test-owned uninstall cleanup failed: " + $_.Exception.Message)
            }
        }
    }
    # The GUID-scoped temporary root is exclusively owned by this script.
    if (Test-Path -LiteralPath $root -PathType Container) {
        Remove-Item -LiteralPath $root -Recurse -Force -ErrorAction SilentlyContinue
    }
}

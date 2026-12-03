#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
<#
.SYNOPSIS
    Smoke-test Release x64 Inno Setup installation and uninstallation.
.DESCRIPTION
    Executes the trusted Release installer on a disposable CI runner, using
    a GUID-scoped directory under TEMP and no shortcuts. This is a non-GUI
    integration check, NOT a substitute for clean Windows 11 VM acceptance.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$InstallerPath,
    [string]$PortableDirectory,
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

$uninstallAttempted = $false
try {
    $installLog = Join-Path $root 'setup.log'
    $installArguments = @('/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART',
                          '/NOICONS', ('/DIR="' + $target + '"'),
                          ('/LOG="' + $installLog + '"'))
    Invoke-BoundedSetup -Executable $installer -Arguments $installArguments -Description 'Release Setup'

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

    $uninstallers = @(Get-ChildItem -LiteralPath $target -File -Filter 'unins*.exe')
    if ($uninstallers.Count -ne 1) {
        throw "Expected one Inno Setup uninstaller under test-owned directory; found $($uninstallers.Count)."
    }

    $uninstallLog = Join-Path $root 'uninstall.log'
    $uninstallArguments = @('/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART',
                            ('/LOG="' + $uninstallLog + '"'))
    $uninstallAttempted = $true
    Invoke-BoundedSetup -Executable $uninstallers[0].FullName -Arguments $uninstallArguments -Description 'Release uninstaller'

    $installedExe = Join-Path $target 'salamand.exe'
    $deadline = [DateTime]::UtcNow.AddSeconds(15)
    while ((Test-Path -LiteralPath $installedExe -PathType Leaf) -and
           [DateTime]::UtcNow -lt $deadline) {
        Start-Sleep -Milliseconds 200
    }
    if (Test-Path -LiteralPath $installedExe -PathType Leaf) {
        throw 'Release uninstaller left salamand.exe in the test installation directory.'
    }
    Write-Host 'PASS: Release x64 Inno Setup installed required files and removed the executable.'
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

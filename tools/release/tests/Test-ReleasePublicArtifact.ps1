#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
<#
.SYNOPSIS
    Regression-test the exact-file contract for a downloaded public Release artifact.
.DESCRIPTION
    Uses synthetic, non-executable package fixtures. Never installs or launches code.
    The ordinary build directory may include private Debug packages; a downloaded
    public artifact must contain only the two Release files and the manifest.
#>
[CmdletBinding()]
param()

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$verifier = Join-Path $PSScriptRoot 'Test-ReleaseChecksumManifest.ps1'
$fixture = Join-Path ([IO.Path]::GetTempPath()) ('OpenSal-PublicArtifact-' + [Guid]::NewGuid().ToString('N'))
$root = Join-Path $fixture 'payload'
[void][IO.Directory]::CreateDirectory($root)

function Assert-Rejected {
    <#
    .SYNOPSIS
        Require verification to fail for a deliberately invalid public artifact.
    #>
    param([Parameter(Mandatory)][string]$Reason, [string]$Path = $root, [string]$ExpectedMessage)

    $rejected = $false
    try {
        & $verifier -DistributionDirectory $Path -RequirePublicOnly *> $null
    }
    catch {
        if ($ExpectedMessage -and $_.Exception.Message -cne $ExpectedMessage) { throw }
        $rejected = $true
    }
    if (-not $rejected) {
        throw "Public artifact verifier accepted invalid fixture: $Reason"
    }
}

# The InstallerPath parameter is a typed string. Its resolved PathInfo must
# not be assigned to that same case-insensitive variable. Exercise the actual
# smoke preflight with a directory so no installer can ever be launched.
function Assert-InstallerDirectoryRejected {
    param([string]$Path, [string]$ExpectedPath)

    $failure = $null
    try {
        & (Join-Path $PSScriptRoot 'Test-ReleaseInstaller.ps1') -InstallerPath $Path
    }
    catch {
        $failure = $_
    }
    if ($null -eq $failure) {
        throw 'Installer smoke accepted a directory instead of an executable.'
    }
    if ($failure.Exception.Message -cne "Release installer missing: $ExpectedPath") {
        throw "Unexpected installer preflight error: $($failure.Exception.Message)"
    }
}

try {
    # Arrange: an exact three-file public artifact, with two synthetic payloads.
    $names = @('OpenSalamander-Release-x64.7z', 'OpenSalamander-Release-x64-Setup.exe')
    foreach ($name in $names) {
        [IO.File]::WriteAllBytes((Join-Path $root $name), [byte[]](1, 42, 127))
    }
    $lines = foreach ($name in $names) {
        '{0} *{1}' -f (Get-FileHash -LiteralPath (Join-Path $root $name) -Algorithm SHA256).Hash.ToLowerInvariant(), $name
    }
    Set-Content -LiteralPath (Join-Path $root 'SHA256SUMS-Release.txt') -Value $lines -Encoding ascii

    # Act / Assert: a valid artifact passes strict verification.
    & $verifier -DistributionDirectory $root -RequirePublicOnly

    # The same three valid files must be rejected when reached through a link.
    $aliasPath = Join-Path $fixture 'alias'
    $linkType = if ($IsWindows) { 'Junction' } else { 'SymbolicLink' }
    [void](New-Item -Path $fixture -Name 'alias' -ItemType $linkType -Target $root)
    try {
        Assert-Rejected 'linked distribution root' -Path $aliasPath `
            -ExpectedMessage 'Release distribution root is a reparse point.'
    }
    finally { [IO.Directory]::Delete($aliasPath, $false) }

    if ($IsWindows) {
        Assert-InstallerDirectoryRejected -Path $root -ExpectedPath (Resolve-Path -LiteralPath $root).ProviderPath
    }
    else {
        Write-Host 'SKIP: installer preflight regression requires Windows.'
    }

    # Reproduce the reported mismatch between the PowerShell location and
    # the process current directory without touching any external files.
    $previousProcessDirectory = [Environment]::CurrentDirectory
    Push-Location -LiteralPath $root
    try {
        [Environment]::CurrentDirectory = [IO.Path]::GetDirectoryName($root)
        if ([Environment]::CurrentDirectory -eq (Get-Location).ProviderPath) {
            throw 'Relative-path regression prerequisite not established.'
        }
        & $verifier -DistributionDirectory '.' -RequirePublicOnly
        if ($IsWindows) {
            Assert-InstallerDirectoryRejected -Path '.' -ExpectedPath (Get-Location).ProviderPath
            Write-Host 'PASS: installer preflight preserves PathInfo for absolute and relative paths; no installer executed.'
        }
        Write-Host 'PASS: relative paths resolve against the PowerShell file-system location.'
    }
    finally {
        Pop-Location
        [Environment]::CurrentDirectory = $previousProcessDirectory
    }

    # The internal build directory is allowed to retain private Debug packages,
    # but a downloaded public artifact must categorically reject them.
    $extra = Join-Path $root 'OpenSalamander-Debug-x64.7z'
    [IO.File]::WriteAllBytes($extra, [byte[]](1, 2, 3))
    & $verifier -DistributionDirectory $root *> $null
    Assert-Rejected 'Debug package present'
    Remove-Item -LiteralPath $extra -Force

    $hidden = Join-Path $root '.unexpected-hidden'
    [IO.File]::WriteAllBytes($hidden, [byte[]](4))
    Assert-Rejected 'hidden unlisted file'
    Remove-Item -LiteralPath $hidden -Force

    $unexpectedDirectory = Join-Path $root 'unlisted'
    [void][IO.Directory]::CreateDirectory($unexpectedDirectory)
    Assert-Rejected 'unexpected directory'
    Remove-Item -LiteralPath $unexpectedDirectory -Recurse -Force

    # A corrupt public package is rejected regardless of the exact-file check.
    [IO.File]::WriteAllBytes((Join-Path $root $names[0]), [byte[]](9))
    Assert-Rejected 'altered checksum'

    Write-Host 'PASS: public Release artifact accepts exactly two intact packages and one manifest.'
}
finally {
    # Only the unique test-owned fixture is deleted.
    Remove-Item -LiteralPath $fixture -Recurse -Force -ErrorAction SilentlyContinue
}

#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
<#
.SYNOPSIS
    Exercise positive and fail-closed portable-package checksum verification.
#>
[CmdletBinding()]
param()
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$validator = Join-Path $PSScriptRoot 'Test-PortableManifest.ps1'
$fixture = Join-Path ([IO.Path]::GetTempPath()) ('OpenSal-PortableManifest-' + [Guid]::NewGuid().ToString('N'))
$root = Join-Path $fixture 'payload'
[void][IO.Directory]::CreateDirectory($root)
function Assert-InvalidPackage {
    <# .SYNOPSIS Require invalid test fixtures to be rejected. #>
    param([string]$Description, [string]$Path = $root, [string]$ExpectedMessage)
    $rejected = $false
    try { & $validator -ExtractedDirectory $Path *> $null }
    catch {
        if ($ExpectedMessage -and $_.Exception.Message -cne $ExpectedMessage) { throw }
        $rejected = $true
    }
    if (-not $rejected) { throw "Accepted invalid portable fixture: $Description" }
}
try {
    # Arrange
    $dataFile = Join-Path $root 'sample.txt'
    [IO.File]::WriteAllBytes($dataFile, [byte[]](1,2,3,4))
    $hash = (Get-FileHash -LiteralPath $dataFile -Algorithm SHA256).Hash.ToLowerInvariant()
    $manifest = Join-Path $root 'SHA256SUMS.txt'
    Set-Content -LiteralPath $manifest -Value ("$hash *sample.txt") -Encoding utf8

    # Act / Assert
    & $validator -ExtractedDirectory $root

    # The same valid payload must be rejected when reached through a link.
    $aliasPath = Join-Path $fixture 'alias'
    $linkType = if ($IsWindows) { 'Junction' } else { 'SymbolicLink' }
    [void](New-Item -Path $fixture -Name 'alias' -ItemType $linkType -Target $root)
    try {
        Assert-InvalidPackage 'linked package root' -Path $aliasPath `
            -ExpectedMessage 'Portable extraction root is a reparse point.'
    }
    finally { [IO.Directory]::Delete($aliasPath, $false) }

    # Reproduce the reported mismatch between the PowerShell location and
    # the process current directory without touching any external files.
    $previousProcessDirectory = [Environment]::CurrentDirectory
    Push-Location -LiteralPath $root
    try {
        [Environment]::CurrentDirectory = [IO.Path]::GetDirectoryName($root)
        if ([Environment]::CurrentDirectory -eq (Get-Location).ProviderPath) {
            throw 'Relative-path regression prerequisite not established.'
        }
        & $validator -ExtractedDirectory '.'
        Write-Host 'PASS: relative paths resolve against the PowerShell file-system location.'
    }
    finally {
        Pop-Location
        [Environment]::CurrentDirectory = $previousProcessDirectory
    }
    [IO.File]::WriteAllBytes($dataFile, [byte[]](1,2,9,4))
    Assert-InvalidPackage 'tampered content'
    [IO.File]::WriteAllBytes($dataFile, [byte[]](1,2,3,4))

    $extra = Join-Path $root '.private.pdb'
    [IO.File]::WriteAllBytes($extra, [byte[]](42))
    Assert-InvalidPackage 'unlisted hidden file'
    Remove-Item -LiteralPath $extra

    Set-Content -LiteralPath $manifest -Value @("$hash *sample.txt","$hash *sample.txt") -Encoding utf8
    Assert-InvalidPackage 'duplicate manifest entry'
    Set-Content -LiteralPath $manifest -Value ("$hash *../escape.txt") -Encoding utf8
    Assert-InvalidPackage 'path traversal'
    Write-Host 'PASS: portable manifest detects byte changes, unlisted files, duplicates and traversal.'
}
finally { Remove-Item -LiteralPath $fixture -Recurse -Force -ErrorAction SilentlyContinue }

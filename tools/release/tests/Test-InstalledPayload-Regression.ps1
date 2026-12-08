#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
<#
.SYNOPSIS
    Verify installer-content comparison with disposable synthetic fixtures.
#>
[CmdletBinding()]
param()

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$validator = Join-Path $PSScriptRoot 'Test-InstalledPayload.ps1'
. (Join-Path $PSScriptRoot '..\Package-Helpers.ps1')
$root = Join-Path ([IO.Path]::GetTempPath()) ('OpenSal-InstalledPayload-' + [Guid]::NewGuid().ToString('N'))
$portable = Join-Path $root 'portable'
$installed = Join-Path $root 'installed'
[void][IO.Directory]::CreateDirectory($portable)
[void][IO.Directory]::CreateDirectory($installed)

function Assert-Rejected {
    <#
    .SYNOPSIS
        Require invalid installed-content fixtures to fail.
    #>
    param([Parameter(Mandatory)][string]$Reason,
          [string]$PortablePath = $portable,
          [string]$InstalledPath = $installed,
          [string]$ExpectedMessage)
    $rejected = $false
    try { & $validator -PortableDirectory $PortablePath -InstalledDirectory $InstalledPath *> $null }
    catch {
        if ($ExpectedMessage -and $_.Exception.Message -notlike $ExpectedMessage) { throw }
        $rejected = $true
    }
    if (-not $rejected) { throw "Invalid installed payload accepted: $Reason" }
}

try {
    # Arrange: exact source files plus Inno Setup's expected uninstall pair.
    $name = 'Café_日本語.txt'
    foreach ($directory in @($portable, $installed)) {
        [IO.File]::WriteAllBytes((Join-Path $directory $name), [byte[]](1, 2, 3, 255))
    }
    [IO.File]::WriteAllBytes((Join-Path $installed 'unins000.exe'), [byte[]](4))
    [IO.File]::WriteAllBytes((Join-Path $installed 'unins000.dat'), [byte[]](5))

    # Act / Assert
    & $validator -PortableDirectory $portable -InstalledDirectory $installed

    # Use two aliases of the otherwise valid inventories. Refusal must come
    # from the root guard, not a byte mismatch elsewhere in the payload.
    $portableAlias = Join-Path $root 'portable-alias'
    $installedAlias = Join-Path $root 'installed-alias'
    $createdAliases = [Collections.Generic.List[string]]::new()
    try {
        $null = New-Item -ItemType Junction -Path $portableAlias -Target $portable -ErrorAction Stop
        $createdAliases.Add($portableAlias)
        $null = New-Item -ItemType Junction -Path $installedAlias -Target $installed -ErrorAction Stop
        $createdAliases.Add($installedAlias)
        Assert-Rejected 'portable root is a junction' -PortablePath $portableAlias -ExpectedMessage 'Unsafe payload comparison root:*'
        Assert-Rejected 'installed root is a junction' -InstalledPath $installedAlias -ExpectedMessage 'Unsafe payload comparison root:*'
    }
    finally {
        # Delete only the junction entries, never recursively through them.
        foreach ($alias in $createdAliases) { [IO.Directory]::Delete($alias, $false) }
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
        & $validator -PortableDirectory './portable' -InstalledDirectory './installed'
        Write-Host 'PASS: relative paths resolve against the PowerShell file-system location.'
    }
    finally {
        Pop-Location
        [Environment]::CurrentDirectory = $previousProcessDirectory
    }
    [IO.File]::WriteAllBytes((Join-Path $installed $name), [byte[]](8))
    Assert-Rejected 'modified byte content'
    [IO.File]::WriteAllBytes((Join-Path $installed $name), [byte[]](1, 2, 3, 255))

    Remove-Item -LiteralPath (Join-Path $installed $name)
    Assert-Rejected 'missing application file'
    [IO.File]::WriteAllBytes((Join-Path $installed $name), [byte[]](1, 2, 3, 255))

    [IO.File]::WriteAllBytes((Join-Path $installed 'unlisted.dll'), [byte[]](6))
    Assert-Rejected 'unlisted binary'
    Remove-Item -LiteralPath (Join-Path $installed 'unlisted.dll')

    Remove-Item -LiteralPath (Join-Path $installed 'unins000.dat')
    Assert-Rejected 'incomplete uninstall metadata'
    Write-Host 'PASS: installed payload integrity accepts exact source files and rejects tampering.'

    $afterUninstall = [IO.Directory]::CreateDirectory((Join-Path $root 'after-uninstall')).FullName
    $userData = Join-Path $afterUninstall 'user-data.txt'
    [IO.File]::WriteAllText($userData, 'keep this document')
    $userHash = (Get-FileHash -LiteralPath $userData -Algorithm SHA256).Hash
    $arguments = @{ Root = $afterUninstall; UserDataName = 'user-data.txt'; UserDataHash = $userHash }
    if (@(Get-ReleaseUninstallRemainder @arguments).Count -ne 0) {
        throw 'A byte-identical user document must be allowed after uninstall.'
    }

    $plugins = [IO.Directory]::CreateDirectory((Join-Path $afterUninstall 'plugins')).FullName
    [IO.File]::WriteAllBytes((Join-Path $plugins 'leftover.spl'), [byte[]](42))
    [IO.File]::WriteAllBytes((Join-Path $afterUninstall 'unins000.dat'), [byte[]](5))
    $remaining = @(Get-ReleaseUninstallRemainder @arguments)
    if ($remaining.Count -ne 3 -or $remaining -cnotcontains 'plugins' -or
        $remaining -cnotcontains 'plugins/leftover.spl' -or $remaining -cnotcontains 'unins000.dat') {
        throw 'Uninstall validation must detect a leftover plug-in and uninstaller metadata even when salamand.exe is gone.'
    }

    [IO.File]::WriteAllText($userData, 'edited')
    $rejectedChange = $false
    try { $null = Get-ReleaseUninstallRemainder @arguments }
    catch { $rejectedChange = $_.Exception.Message -like '*changed the user test file*' }
    Remove-Item -LiteralPath $userData
    $rejectedRemoval = $false
    try { $null = Get-ReleaseUninstallRemainder @arguments }
    catch { $rejectedRemoval = $_.Exception.Message -like '*removed the user test file*' }
    if (-not $rejectedChange -or -not $rejectedRemoval) {
        throw 'Uninstall validation must reject changed or missing user data.'
    }
    Write-Host 'PASS: uninstall checks report leftover installation files and preserve the user test file.'
}
finally {
    Remove-Item -LiteralPath $root -Force -Recurse -ErrorAction SilentlyContinue
}

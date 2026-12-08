#requires -Version 7.4
<#
.SYNOPSIS
    Update, rebuild, compile HTML help, validate, and package Open Salamander.
.DESCRIPTION
    Creates Debug and Release x64 portable 7z archives and Inno Setup installers.
    The Debug artifacts contain non-redistributable Microsoft debug runtimes and
    are exclusively for testing on computers owned by the developer.
    Full clean-machine compatibility must be validated in a clean Windows 11 VM.
.EXAMPLE
    pwsh -File .\tools\release\Update-Build-Test-Package.ps1
.EXAMPLE
    pwsh -File .\tools\release\Update-Build-Test-Package.ps1 -SkipUpdate -SkipInstaller
#>
[CmdletBinding()]
param(
    [string]$BuildRoot,
    [switch]$SkipUpdate,
    [switch]$SkipInstaller,
    [switch]$SkipBuild,
    [ValidateSet('Delta', 'Rebuild', 'Clean')][string]$BuildMode = 'Rebuild'
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
. (Join-Path $PSScriptRoot 'Package-Helpers.ps1')
. (Join-Path $PSScriptRoot 'Build-Helpers.ps1')

$repository = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..')).ProviderPath
$solution = Join-Path $repository 'src\vcxproj\salamand.sln'
if ([string]::IsNullOrWhiteSpace($BuildRoot)) {
    $BuildRoot = Join-Path $repository '.Build'
}
$buildRootFull = [IO.Path]::GetFullPath($BuildRoot)
$env:OPENSAL_BUILD_DIR = $buildRootFull.TrimEnd('\') + '\'
$artifactDir = Join-Path $buildRootFull 'dist'
$stageRoot = Join-Path $buildRootFull 'package-stage'
$variantPaths = @{
    Debug = Join-Path $buildRootFull 'salamander\Debug_x64'
    Release = Join-Path $buildRootFull 'salamander\Release_x64'
}

Assert-BuildDirectory -Repository $repository -BuildRoot $buildRootFull

if (-not (Test-Path -LiteralPath $solution -PathType Leaf)) {
    throw "Solution does not exist: $solution"
}

if (-not $SkipUpdate) {
    Write-Host 'Checking Git working tree and updating current branch...'
    $dirty = @(& git -C $repository status --porcelain --untracked-files=normal)
    if ($LASTEXITCODE -ne 0) { throw 'git status failed.' }
    if ($dirty.Count -gt 0) { throw "Working tree is not clean. Commit or stash changes, or run with -SkipUpdate. $($dirty -join '; ')" }
    $currentBranch = (& git -C $repository branch --show-current).Trim()
    if ($LASTEXITCODE -ne 0 -or [string]::IsNullOrWhiteSpace($currentBranch)) {
        throw 'Cannot update while HEAD is detached.'
    }
    $beforeUpdate = (& git -C $repository rev-parse HEAD).Trim()
    if ($LASTEXITCODE -ne 0) { throw 'Unable to read current Git revision.' }
    Invoke-Checked 'git' @('-C', $repository, 'fetch', '--prune', 'origin')
    Invoke-Checked 'git' @('-C', $repository, 'pull', '--ff-only', 'origin', $currentBranch)
    $afterUpdate = (& git -C $repository rev-parse HEAD).Trim()
    if ($LASTEXITCODE -ne 0) { throw 'Unable to read updated Git revision.' }
    if ($afterUpdate -ne $beforeUpdate) {
        $changedPipeline = @(& git -C $repository diff --name-only $beforeUpdate $afterUpdate -- 'tools/release/Update-Build-Test-Package.ps1' 'tools/release/Package-Helpers.ps1' 'tools/release/Build-Helpers.ps1' 'tools/release/OpenSalamander.iss' 'tools/release/Release-Payload.tsv' 'tools/release/tests/Test-PortableManifest.ps1')
        if ($LASTEXITCODE -ne 0) { throw 'Unable to compare pipeline versions after Git update.' }
        if ($changedPipeline.Count -gt 0) {
            throw 'The update changed release pipeline scripts. Run the command again to load the new version safely.'
        }
    }
}

$vsDir = Get-VisualStudio2026
$msbuild = Join-Path $vsDir 'MSBuild\Current\Bin\MSBuild.exe'
if (-not (Test-Path -LiteralPath $msbuild)) { throw "MSBuild not found: $msbuild" }

$pf86 = [Environment]::GetFolderPath('ProgramFilesX86')
$pf = [Environment]::GetFolderPath('ProgramFiles')
$hhcExe = Find-Executable 'hhc.exe' @(
    (Join-Path $pf86 'HTML Help Workshop\hhc.exe')
)
$sevenZipExe = Find-Executable '7z.exe' @(
    (Join-Path $pf '7-Zip\7z.exe'),
    (Join-Path $pf86 '7-Zip\7z.exe')
)
$dumpbinExe = Find-Executable 'dumpbin.exe' @(
    (Get-ChildItem -LiteralPath (Join-Path $vsDir 'VC\Tools\MSVC') -Directory -ErrorAction SilentlyContinue |
        Sort-Object Name -Descending |
        ForEach-Object { Join-Path $_.FullName 'bin\Hostx64\x64\dumpbin.exe' })
)

$isccExe = $null
if (-not $SkipInstaller) {
    $isccExe = Find-Executable 'ISCC.exe' @(
        (Join-Path $pf86 'Inno Setup 6\ISCC.exe'),
        (Join-Path $pf 'Inno Setup 6\ISCC.exe'),
        (Join-Path $pf86 'Inno Setup 7\ISCC.exe'),
        (Join-Path $pf 'Inno Setup 7\ISCC.exe')
    )
}

$crt = Get-MsvcRuntimeFolders -VisualStudioDir $vsDir

New-Item -ItemType Directory -Path $buildRootFull -Force | Out-Null
New-Item -ItemType Directory -Path $artifactDir -Force | Out-Null
New-Item -ItemType Directory -Path $stageRoot -Force | Out-Null

$source = Get-PackageBuildSourceState -Repository $repository
Write-Host "Packaging source HEAD: $($source.Revision); clean working tree: $($source.Clean); SkipBuild: $SkipBuild"
Write-Host "Release CRT origin: $($crt.Release); MSBuild: $msbuild; dumpbin: $dumpbinExe"
Write-Host "Visual Studio: $vsDir"
Write-Host "Build root: $env:OPENSAL_BUILD_DIR"
Write-Host 'Rebuilding x64 Debug and Release...'

$buildRecord = $null
if ($SkipBuild) {
    $buildRecord = Assert-PackageBuildRecord -BuildRoot $buildRootFull -Source $source -PassThru
    Write-Host 'Rebuild übersprungen: Quellstand und deklarierte Build-Payload geprüft.'
}
if (-not $SkipBuild) {
    Clear-PackageBuildRecord -BuildRoot $buildRootFull
    Invoke-SalamanderBuild -Msbuild $msbuild -Solution $solution -Repository $repository `
        -BuildRoot $buildRootFull -Mode $BuildMode -Invoke {
            param($Executable, $Arguments)
            Invoke-Checked $Executable $Arguments
        }
    Invoke-ZipSfxBuild -Msbuild $msbuild -Repository $repository -BuildRoot $buildRootFull -Mode $BuildMode -Invoke {
        param($Executable, $Arguments)
        Invoke-Checked $Executable $Arguments
    }
    Invoke-UnrarRuntimeBuild -Msbuild $msbuild -Repository $repository -BuildRoot $buildRootFull -Invoke {
        param($Executable, $Arguments)
        Invoke-Checked $Executable $Arguments
    }
}
foreach ($configuration in @('Debug', 'Release')) {
    $expectedBinary = Join-Path $variantPaths[$configuration] 'salamand.exe'
    if (-not (Test-Path -LiteralPath $expectedBinary -PathType Leaf)) {
        throw "Build output is missing: $expectedBinary"
    }
    Assert-ZipSfxPayload -Directory $variantPaths[$configuration]
    Assert-UnrarRuntime -Directory $variantPaths[$configuration]
}

if (-not $SkipBuild) {
    Build-CompiledHelp -Repository $repository -HhcExe $hhcExe -OutputDirectories @(
        $variantPaths.Debug, $variantPaths.Release
    ) -Incremental:($BuildMode -eq 'Delta')
    Write-PackageBuildRecord -Repository $repository -BuildRoot $buildRootFull -Before $source -Mode $BuildMode
    if (Test-Path -LiteralPath (Get-PackageBuildRecordPath -BuildRoot $buildRootFull) -PathType Leaf) {
        $buildRecord = Assert-PackageBuildRecord -BuildRoot $buildRootFull -Source $source -PassThru
    }
}
# The recorded help files are part of the verified payload on SkipBuild;
# do not regenerate them from a different or subsequently modified checkout.

# From this point onward, a failed run must not leave the previous run's
# success manifests advertising an inventory that may have been overwritten.
Clear-DistributionSuccessManifests -Directory $artifactDir

foreach ($configuration in @('Debug', 'Release')) {
    Write-Host "=== Packaging $configuration x64 ==="
    $stage = Join-Path $stageRoot ("OpenSalamander-{0}-x64" -f $configuration)
    New-DistributionStage -BuiltDirectory $variantPaths[$configuration] -Stage $stage -Repository $repository -Configuration $configuration -CrtFolders $crt
    # PKG-01: a successful copy is insufficient. Reject missing mandatory
    # plugins and byte differences between built and staged payloads before
    # creating either a portable archive or an installer.
    & (Join-Path $PSScriptRoot 'Invoke-PluginCoverageInventory.ps1') `
        -Repository $repository -BuiltDirectory $variantPaths[$configuration] `
        -StagedDirectory $stage -RequireMatchingPayloads -RequireSolutionPluginPayloads `
        -RequiredShippedModules @('7zip','checksum','filecomp','renamer','pictview')
    Assert-StagedZipSfx -BuiltDirectory $variantPaths[$configuration] -Stage $stage
    Assert-UnrarRuntime -Directory $stage -ReferenceDirectory $variantPaths[$configuration]
    if ($configuration -eq 'Release') {
        Assert-ReleasePayloadOrigins -Stage $stage -Repository $repository -BuiltDirectory $variantPaths[$configuration] -RuntimeDirectory $crt.Release
    }
    Test-DistributionStage -Stage $stage -Configuration $configuration -DumpbinExe $dumpbinExe
    Assert-StagedBuiltPlugins -BuiltDirectory $variantPaths[$configuration] -Stage $stage

    $archive = Join-Path $artifactDir ("OpenSalamander-{0}-x64.7z" -f $configuration)
    Remove-Item -LiteralPath $archive -Force -ErrorAction SilentlyContinue
    Push-Location $stage
    try {
        Invoke-Checked $sevenZipExe @('a', '-t7z', '-mx=7', '-y', $archive, '.\*')
    }
    finally { Pop-Location }
    Invoke-Checked $sevenZipExe @('t', '-y', $archive)
    if (-not (Test-Path -LiteralPath $archive -PathType Leaf)) {
        throw "Archive was not created: $archive"
    }

    if ($configuration -eq 'Release') {
        $verifyRoot = Join-Path $stageRoot ('verify-release-' + [Guid]::NewGuid().ToString('N'))
        New-Item -ItemType Directory -Path $verifyRoot | Out-Null
        try {
            Invoke-Checked $sevenZipExe @('x', '-y', "-o$verifyRoot", $archive)
            & (Join-Path $PSScriptRoot 'tests\Test-PortableManifest.ps1') -ExtractedDirectory $verifyRoot -RequireReleasePayload
            if ((Get-FileHash -LiteralPath (Join-Path $verifyRoot 'SHA256SUMS.txt') -Algorithm SHA256).Hash -cne
                (Get-FileHash -LiteralPath (Join-Path $stage 'SHA256SUMS.txt') -Algorithm SHA256).Hash) {
                throw 'Extracted Release manifest differs from the verified stage manifest.'
            }
        }
        finally { Remove-Item -LiteralPath $verifyRoot -Recurse -Force }
    }

    if (-not $SkipInstaller) {
        $installer = Join-Path $artifactDir ("OpenSalamander-{0}-x64-Setup.exe" -f $configuration)
        Remove-Item -LiteralPath $installer -Force -ErrorAction SilentlyContinue
        Invoke-Checked $isccExe @(
            "/DSourceDir=$stage",
            "/DOutputDir=$artifactDir",
            "/DConfiguration=$configuration",
            '/DArchitecture=x64',
            (Join-Path $PSScriptRoot 'OpenSalamander.iss')
        )
        if (-not (Test-Path -LiteralPath $installer -PathType Leaf)) {
            throw "Inno Setup did not create the installer: $installer"
        }
    }
}

$artifactManifest = Join-Path $artifactDir 'SHA256SUMS.txt'
$packages = @(Get-CurrentDistributionPackages -Directory $artifactDir -SkipInstaller:$SkipInstaller)
$checksums = foreach ($package in $packages) {
    '{0} *{1}' -f (Get-FileHash -LiteralPath $package.FullName -Algorithm SHA256).Hash.ToLowerInvariant(), $package.Name
}
# Publish only hashes of redistributable Release outputs. The full internal
# manifest above retains Debug hashes for developer-owned test packages.
$publicNames = @('OpenSalamander-Release-x64.7z')
if (-not $SkipInstaller) {
    $publicNames += 'OpenSalamander-Release-x64-Setup.exe'
}
$publicHashes = foreach ($name in $publicNames) {
    $package = Join-Path $artifactDir $name
    if (-not (Test-Path -LiteralPath $package -PathType Leaf)) {
        throw "Release artifact missing before checksum generation: $package"
    }
    '{0} *{1}' -f (Get-FileHash -LiteralPath $package -Algorithm SHA256).Hash.ToLowerInvariant(), $name
}
# Compute both inventories' checksums before publishing either manifest.
# If publication itself fails, do not leave a success marker for this run.
try {
    $afterPackaging = Get-PackageBuildSourceState -Repository $repository
    if ($source.Revision -cne $afterPackaging.Revision -or $source.Clean -ne $afterPackaging.Clean) {
        throw 'Source checkout changed during packaging.'
    }
    if ($null -ne $buildRecord) {
        $finalRecord = Assert-PackageBuildRecord -BuildRoot $buildRootFull -Source $afterPackaging -PassThru
        if ($buildRecord.Mode -cne $finalRecord.Mode -or
            ($buildRecord.Payload -join "`n") -cne ($finalRecord.Payload -join "`n")) {
            throw 'Verified build record changed during packaging.'
        }
    }
    Write-PackageArtifactProvenance -Directory $artifactDir -Source $source -BuildRecord $buildRecord `
        -Checksums $checksums -SkipBuild:$SkipBuild -SkipInstaller:$SkipInstaller
    $checksums | Set-Content -LiteralPath $artifactManifest -Encoding utf8
    $publicHashes | Set-Content -LiteralPath (Join-Path $artifactDir 'SHA256SUMS-Release.txt') -Encoding ascii
}
catch {
    Clear-DistributionSuccessManifests -Directory $artifactDir
    throw
}

Write-Host ''
Write-Host 'Package generation complete. Artifacts:'
$packages | Select-Object Name, Length, FullName | Format-Table -AutoSize
Write-Warning 'Debug packages are INTERNAL TEST ONLY and must not be publicly redistributed.'
Write-Warning 'A clean Windows 11 VM installation/run/uninstall test is still required.'

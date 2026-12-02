#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
# Dot-sourced by the isolated GUI driver. No formatting, mounting or volume
# discovery by guessing; only the explicitly authorized drive is touched.
function Get-AdsFixtureVolume {
    param([string]$Drive)
    $volumes = @(Get-Volume -DriveLetter $Drive -ErrorAction Stop)
    if ($volumes.Count -ne 1 -or [string]::IsNullOrWhiteSpace($volumes[0].UniqueId)) {
        throw "Cannot identify test volume $Drive unambiguously."
    }
    return $volumes[0]
}

function Assert-AdsOrdinaryDirectory {
    param([string]$Path)
    $directory = [IO.DirectoryInfo]::new($Path)
    while ($null -ne $directory) {
        if (-not $directory.Exists -or
            ($directory.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "Missing or reparse-point test directory: $($directory.FullName)"
        }
        $directory = $directory.Parent
    }
}

function Assert-AdsFileBytes {
    param([string]$Path, [string]$Hash)
    Assert-True ([IO.File]::Exists($Path)) "Expected regular fixture file exists: $Path"
    Assert-True (-not ([IO.File]::GetAttributes($Path) -band [IO.FileAttributes]::ReparsePoint)) 'Fixture file is not a reparse point'
    Assert-True ([IO.FileInfo]::new($Path).Length -eq 18MB) 'Main stream length is 18 MiB'
    Assert-True ((Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -ceq $Hash) 'Main stream SHA256 is unchanged'
}

function Assert-AdsSourceStreams {
    param($Fixture)
    Assert-AdsFileBytes -Path $Fixture.Source -Hash $Fixture.Hash
    $streams = @(Get-Item -LiteralPath $Fixture.Source -Stream *)
    $default = @($streams | Where-Object Stream -CEQ ':$DATA')
    $named = @($streams | Where-Object Stream -CNE ':$DATA')
    Assert-True ($default.Count -eq 1 -and $default[0].Length -eq 18MB) 'Exactly one unnamed data stream'
    if ($Fixture.Case -eq 'NoStream') {
        Assert-True ($named.Count -eq 0) 'No named source streams'
    }
    elseif ($Fixture.Case -eq 'EmptyStream') {
        Assert-True ($named.Count -eq 1 -and $named[0].Stream -ceq 'EmptyStream' -and $named[0].Length -eq 0) 'Exact empty ADS name and zero-byte size'
    }
    else {
        Assert-True ($named.Count -eq 1 -and $named[0].Stream -ceq 'TestData' -and $named[0].Length -eq $Fixture.AdsBytes.Length) 'Exact nonempty ADS name and size'
        $actual = [byte[]](Get-Content -LiteralPath $Fixture.Source -Stream TestData -AsByteStream -Raw)
        Assert-True ([Linq.Enumerable]::SequenceEqual[byte]($actual, $Fixture.AdsBytes)) 'Exact named stream bytes'
    }
}

function Initialize-CrossVolumeAdsFixture {
    param([ValidateSet('EmptyStream','DataStream','NoStream')][string]$Case)
    $drive = $env:OPENSAL_ADS_TEST_DRIVE
    if ($drive -notmatch '^[A-Za-z]$') {
        throw 'Set OPENSAL_ADS_TEST_DRIVE to one explicitly authorized exFAT/FAT32 drive letter.'
    }
    $temp = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
    $sourceDrive = [IO.Path]::GetPathRoot($temp)
    if ($sourceDrive -notmatch '^[A-Za-z]:\\$') { throw 'NTFS source TEMP must be a local drive path.' }
    Assert-AdsOrdinaryDirectory -Path $temp
    $sourceVolume = Get-AdsFixtureVolume -Drive $sourceDrive.Substring(0,1)
    $targetVolume = Get-AdsFixtureVolume -Drive $drive
    if ($sourceVolume.FileSystem -ne 'NTFS' -or
        $targetVolume.FileSystem -notin @('exFAT','FAT32') -or
        $sourceVolume.UniqueId -eq $targetVolume.UniqueId -or
        $sourceVolume.SizeRemaining -lt 32MB -or $targetVolume.SizeRemaining -lt 32MB) {
        throw 'Requires distinct NTFS TEMP and exFAT/FAT32 test volumes, each with at least 32 MiB free.'
    }
    $driveRoot = $drive.ToUpperInvariant() + ':\'
    Assert-AdsOrdinaryDirectory -Path $driveRoot
    if (Test-Path -LiteralPath $root) { throw 'Refusing existing source fixture root.' }
    $targetDir = Join-Path $driveRoot ('OpenSal-ADS-' + [guid]::NewGuid().ToString('N'))
    if (Test-Path -LiteralPath $targetDir) { throw 'Refusing existing target fixture root.' }
    [void](New-Item -ItemType Directory -Path $root -ErrorAction Stop)
    [void](New-Item -ItemType Directory -Path $source -ErrorAction Stop)
    [void](New-Item -ItemType Directory -Path $targetDir -ErrorAction Stop)
    $script:adsTargetDir = $targetDir
    $script:adsTargetVolumeId = $targetVolume.UniqueId
    Assert-AdsOrdinaryDirectory -Path $targetDir
    Write-Host "ADS fixture: $($sourceVolume.FileSystem) -> $($targetVolume.FileSystem); source=$source; target=$targetDir"
    $name = switch ($Case) {
        EmptyStream { '東京_Leer.bin' }
        DataStream  { '東京_Daten.bin' }
        NoStream    { '東京_Ohne.bin' }
    }
    $bytes = [byte[]]::new(18MB)
    $bytes[0] = 0xA7
    $bytes[1048576] = 0x5C
    $bytes[$bytes.Length - 1] = 0xE2
    $sourceFile = Join-Path $source $name
    $fixture = [pscustomobject]@{
        Case = $Case
        Name = $name
        Source = $sourceFile
        Target = Join-Path $targetDir $name
        Hash = [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($bytes))
        AdsBytes = [Text.Encoding]::UTF8.GetBytes('ADS-Test')
    }
    Assert-True ($fixture.Source.Length -lt 260 -and $fixture.Target.Length -lt 260) 'Short Unicode paths isolate ADS behavior'
    [IO.File]::WriteAllBytes($sourceFile, $bytes)
    if ($Case -eq 'EmptyStream') {
        Set-Content -LiteralPath $sourceFile -Stream EmptyStream -Value '' -NoNewline -Encoding utf8NoBOM
    }
    elseif ($Case -eq 'DataStream') {
        Set-Content -LiteralPath $sourceFile -Stream TestData -Value 'ADS-Test' -NoNewline -Encoding utf8NoBOM
    }
    Assert-AdsSourceStreams -Fixture $fixture
    return $fixture
}

function Invoke-CrossVolumeAdsCase {
    param($Fixture)
    $pidOfTest = [uint32]$process.Id
    Assert-True ((Read-PanelPath) -ceq $source) 'Source panel identity verified'
    Send-Keys '{TAB}'
    Go-ToPath $script:adsTargetDir
    Assert-True ((Read-PanelPath) -ceq $script:adsTargetDir) 'Streamless target panel identity verified'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $source) 'Returned to source panel'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq $Fixture.Name) 'Exact Unicode source selected'
    Assert-True ((Read-FocusedFullname) -ceq $Fixture.Source) 'Exact source full path verified'
    Assert-AdsSourceStreams -Fixture $Fixture
    Assert-True (@(Get-ChildItem -LiteralPath $script:adsTargetDir -Force).Count -eq 0) 'Target directory initially empty'
    Send-Keys '{F6}'
    Wait-Until {
        [SalamanderGuiNative]::FindLegacyModal($mainWindowHandle, $pidOfTest, 'Unicode move') -ne [IntPtr]::Zero
    } 'owned Unicode F6 confirmation'
    $confirmation = [SalamanderGuiNative]::FindLegacyModal($mainWindowHandle, $pidOfTest, 'Unicode move')
    $prompt = [SalamanderGuiNative]::ReadCrossVolumeAdsDialogText($confirmation, $mainWindowHandle, $pidOfTest)
    Assert-True ($prompt.Contains('Move the Unicode file to the other panel?', [StringComparison]::Ordinal) -and
        $prompt.Contains($Fixture.Name, [StringComparison]::Ordinal) -and
        $prompt.Contains('Destination: ' + $script:adsTargetDir, [StringComparison]::OrdinalIgnoreCase) -and
        $prompt.Contains('A cross-volume move will use the existing background worker.', [StringComparison]::Ordinal)) 'Confirmation names exact file, destination and worker route'
    $currentVolume = Get-AdsFixtureVolume -Drive $script:adsTargetDir.Substring(0,1)
    Assert-True ($currentVolume.UniqueId -eq $script:adsTargetVolumeId -and $currentVolume.FileSystem -in @('exFAT','FAT32')) 'Authorized target volume still present'
    Assert-AdsOrdinaryDirectory -Path $script:adsTargetDir
    [SalamanderGuiNative]::PostOwnedCopyDialogButton($confirmation, $pidOfTest, 1)
    if ($Fixture.Case -eq 'NoStream') {
        Wait-Until {
            [IO.File]::Exists($Fixture.Target) -and -not (Test-Path -LiteralPath $Fixture.Source) -and
                -not (Get-TestDialog)
        } 'stream-free F6 completion and source removal' -TimeoutSecondsOverride 120
        Assert-AdsFileBytes -Path $Fixture.Target -Hash $Fixture.Hash
        Assert-True (@(Get-ChildItem -LiteralPath $source -Force).Count -eq 0) 'Source directory empty after move'
        $targets = @(Get-ChildItem -LiteralPath $script:adsTargetDir -Force)
        Assert-True ($targets.Count -eq 1 -and $targets[0].Name -ceq $Fixture.Name) 'Exactly one target with exact Unicode name'
    }
    else {
        Wait-Until {
            [SalamanderGuiNative]::FindLegacyModal($mainWindowHandle, $pidOfTest, 'Unicode copy') -ne [IntPtr]::Zero
        } 'owned ADS preflight refusal'
        $errorDialog = [SalamanderGuiNative]::FindLegacyModal($mainWindowHandle, $pidOfTest, 'Unicode copy')
        $detail = [SalamanderGuiNative]::ReadCrossVolumeAdsDialogText($errorDialog, $mainWindowHandle, $pidOfTest)
        Write-Host "ADS refusal: $detail"
        # GetErrorTextW in salamdr2.cpp prefixes the original Win32 error.
        # ERROR_NOT_SUPPORTED == 50; no locale-dependent string matching.
        Assert-True ($detail -match '(?m)^\(50\)\s+\S') 'ADS preflight reports ERROR_NOT_SUPPORTED (50)'
        Assert-AdsSourceStreams -Fixture $Fixture
        Assert-True (@(Get-ChildItem -LiteralPath $script:adsTargetDir -Force).Count -eq 0) 'No target created before refusal'
        [SalamanderGuiNative]::PostVerifiedAdsRefusalClose(
            $errorDialog, $mainWindowHandle, $pidOfTest, $detail)
        Wait-Until {
            -not [SalamanderGuiNative]::IsWindow($errorDialog) -and
                [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle) -and
                -not (Get-TestDialog)
        } 'ADS refusal window destroyed and main window enabled'
        Assert-AdsSourceStreams -Fixture $Fixture
        $sources = @(Get-ChildItem -LiteralPath $source -Force)
        Assert-True ($sources.Count -eq 1 -and $sources[0].Name -ceq $Fixture.Name) 'Exactly the original Unicode source remains'
        Assert-True (@(Get-ChildItem -LiteralPath $script:adsTargetDir -Force).Count -eq 0) 'No target exists after refusal'
    }
    Write-Host "PASS: physical cross-volume F6 $($Fixture.Case)"
}

function Remove-CrossVolumeAdsTarget {
    param($Fixture)
    if ($null -eq $Fixture -or $script:adsTargetDir -notmatch '^[A-Za-z]:\\OpenSal-ADS-[0-9a-f]{32}$') {
        throw 'Refusing cleanup of unverified ADS target directory.'
    }
    $volume = Get-AdsFixtureVolume -Drive $script:adsTargetDir.Substring(0,1)
    if ($volume.UniqueId -ne $script:adsTargetVolumeId -or $volume.FileSystem -notin @('exFAT','FAT32')) {
        throw 'Target volume identity or filesystem changed; refusing cleanup.'
    }
    Assert-AdsOrdinaryDirectory -Path $script:adsTargetDir
    $entries = @(Get-ChildItem -LiteralPath $script:adsTargetDir -Force)
    if ($Fixture.Case -eq 'NoStream') {
        Assert-True ($entries.Count -eq 1 -and $entries[0].Name -ceq $Fixture.Name) 'Only the verified target may be removed'
        Assert-AdsFileBytes -Path $Fixture.Target -Hash $Fixture.Hash
        [IO.File]::Delete($Fixture.Target)
    }
    elseif ($entries.Count -ne 0) { throw 'Unexpected target entries; refusing cleanup.' }
    # Never recursively delete an external-volume tree.
    [IO.Directory]::Delete($script:adsTargetDir, $false)
    Write-Host 'PASS: explicitly authorized ADS target fixture cleaned'
}

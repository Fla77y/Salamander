#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
# Dot-sourced by the isolated driver. Reuse read-only volume/path checks
# from CrossVolume-AdsGuiCase.ps1; no changes to the ADS test behavior.
function Get-RecursiveFixtureInventory {
    param([string]$Directory)
    Assert-AdsOrdinaryDirectory -Path $Directory
    $pending = [Collections.Generic.Queue[string]]::new()
    $pending.Enqueue($Directory)
    $inventory = [Collections.Generic.List[object]]::new()
    while ($pending.Count -gt 0) {
        $current = $pending.Dequeue()
        foreach ($item in @(Get-ChildItem -LiteralPath $current -Force)) {
            if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
                throw "Unexpected reparse point: $($item.FullName)"
            }
            $relative = [IO.Path]::GetRelativePath($Directory, $item.FullName)
            if ($item.PSIsContainer) {
                $pending.Enqueue($item.FullName)
                $inventory.Add([pscustomobject]@{ Path=$relative; Type='Directory'; Length=0; Hash=''; Streams=@() })
                continue
            }
            $streams = @(
                foreach ($stream in @(Get-Item -LiteralPath $item.FullName -Stream * | Sort-Object Stream -CaseSensitive)) {
                    $hash = if ($stream.Stream -ceq ':$DATA') {
                        (Get-FileHash -LiteralPath $item.FullName -Algorithm SHA256).Hash
                    }
                    else {
                        $bytes = [byte[]]@(Get-Content -LiteralPath $item.FullName -Stream $stream.Stream -AsByteStream)
                        if ($bytes.Length -ne $stream.Length) { throw 'ADS read length mismatch.' }
                        [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($bytes))
                    }
                    [pscustomobject]@{ Name=$stream.Stream; Length=$stream.Length; Hash=$hash }
                }
            )
            $default = @($streams | Where-Object Name -CEQ ':$DATA')
            Assert-True ($default.Count -eq 1 -and $default[0].Length -eq $item.Length) "Unnamed stream identity: $relative"
            $inventory.Add([pscustomobject]@{ Path=$relative; Type='File'; Length=$item.Length; Hash=$default[0].Hash; Streams=$streams })
        }
    }
    return @($inventory | Sort-Object Path -CaseSensitive)
}

function Assert-RecursiveFixtureUnchanged {
    param($Fixture)
    $sourceNow = ConvertTo-Json -InputObject @(Get-RecursiveFixtureInventory -Directory $source) -Depth 8 -Compress
    $targetNow = ConvertTo-Json -InputObject @(Get-RecursiveFixtureInventory -Directory $script:recursiveTargetDir) -Depth 8 -Compress
    if ($sourceNow -cne $Fixture.SourceInventory -or $targetNow -cne $Fixture.TargetInventory) {
        Write-Host "Expected source inventory: $($Fixture.SourceInventory)"
        Write-Host "Actual source inventory: $sourceNow"
        Write-Host "Expected target inventory: $($Fixture.TargetInventory)"
        Write-Host "Actual target inventory: $targetNow"
        throw 'Recursive transfer changed source or target inventory.'
    }
    Write-Host 'PASS: exact source and target tree names, sizes, SHA256 and all file stream names, sizes and hashes unchanged'
}

function Initialize-CrossVolumeRecursiveFixture {
    $drive = $env:OPENSAL_RECURSIVE_TEST_DRIVE
    if ($drive -notmatch '^[A-Za-z]$') {
        throw 'Set OPENSAL_RECURSIVE_TEST_DRIVE to one explicitly authorized NTFS drive letter.'
    }
    $temp = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
    $sourceDrive = [IO.Path]::GetPathRoot($temp)
    if ($sourceDrive -notmatch '^[A-Za-z]:\\$') { throw 'NTFS source TEMP must be local.' }
    Assert-AdsOrdinaryDirectory -Path $temp
    $sourceVolume = Get-AdsFixtureVolume -Drive $sourceDrive.Substring(0,1)
    $targetVolume = Get-AdsFixtureVolume -Drive $drive
    if ($sourceVolume.FileSystem -ne 'NTFS' -or $targetVolume.FileSystem -ne 'NTFS' -or
        $sourceVolume.UniqueId -eq $targetVolume.UniqueId -or
        $sourceVolume.SizeRemaining -lt 32MB -or $targetVolume.SizeRemaining -lt 32MB) {
        throw 'Requires two distinct NTFS volumes with 32 MiB free on each.'
    }
    $driveRoot = $drive.ToUpperInvariant() + ':\'
    Assert-AdsOrdinaryDirectory -Path $driveRoot
    $targetDir = Join-Path $driveRoot ('OpenSal-Recursive-' + [guid]::NewGuid().ToString('N'))
    if ((Test-Path -LiteralPath $root) -or (Test-Path -LiteralPath $targetDir)) {
        throw 'Refusing existing fixture root.'
    }
    $leaf = '東京_🚀.bin'
    Assert-True ([SalamanderGuiNative]::HasLossyAnsiPanelPath($leaf)) 'Unicode child must be non-round-trippable in the real Windows ACP'
    Assert-True (-not [SalamanderGuiNative]::HasLossyAnsiPanelPath($source) -and
        -not [SalamanderGuiNative]::HasLossyAnsiPanelPath($targetDir)) 'Legacy parent paths round-trip exactly'
    Assert-True ((Join-Path $source "tree\$leaf").Length -lt 260 -and
        (Join-Path $targetDir "tree\$leaf").Length -lt 260) 'Short paths isolate recursive Unicode safety'
    [void](New-Item -ItemType Directory -Path $root -ErrorAction Stop)
    [void](New-Item -ItemType Directory -Path $source -ErrorAction Stop)
    [void](New-Item -ItemType Directory -Path $targetDir -ErrorAction Stop)
    $script:recursiveTargetDir = $targetDir
    $script:recursiveTargetVolumeId = $targetVolume.UniqueId
    Assert-AdsOrdinaryDirectory -Path $targetDir
    $sourceTree = Join-Path $source 'tree'
    $targetTree = Join-Path $targetDir 'tree'
    [void](New-Item -ItemType Directory -Path $sourceTree,$targetTree -ErrorAction Stop)
    [void](New-Item -ItemType Directory -Path (Join-Path $sourceTree 'empty') -ErrorAction Stop)
    $unicodeFile = Join-Path $sourceTree $leaf
    $bytes = [byte[]]::new(18MB)
    $bytes[0] = 0xA7
    $bytes[$bytes.Length-1] = 0xE2
    [IO.File]::WriteAllBytes($unicodeFile, $bytes)
    [IO.File]::WriteAllBytes((Join-Path $sourceTree 'ASCII.txt'), [Text.Encoding]::UTF8.GetBytes('Source'))
    [IO.File]::WriteAllBytes((Join-Path $targetTree 'Marker.txt'), [Text.Encoding]::UTF8.GetBytes('Destination'))
    Set-Content -LiteralPath $unicodeFile -Stream EmptyStream -Value '' -NoNewline -Encoding utf8NoBOM
    Set-Content -LiteralPath $unicodeFile -Stream TestData -Value 'ADS-Test' -NoNewline -Encoding utf8NoBOM
    $s = @(Get-RecursiveFixtureInventory -Directory $source)
    $t = @(Get-RecursiveFixtureInventory -Directory $targetDir)
    Assert-True ($s.Count -eq 4 -and $t.Count -eq 2) 'Exact initial fixture counts (directories included)'
    $u = @($s | Where-Object Path -CEQ "tree\$leaf")
    Assert-True ($u.Count -eq 1 -and $u[0].Length -eq 18MB -and
        $u[0].Hash -ceq [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($bytes))) 'Original Unicode file contents'
    $empty = @($u[0].Streams | Where-Object Name -CEQ 'EmptyStream')
    $data = @($u[0].Streams | Where-Object Name -CEQ 'TestData')
    Assert-True ($u[0].Streams.Count -eq 3 -and $empty.Count -eq 1 -and $empty[0].Length -eq 0 -and
        $data.Count -eq 1 -and $data[0].Length -eq 8 -and
        $data[0].Hash -ceq [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData([Text.Encoding]::UTF8.GetBytes('ADS-Test')))) 'Original empty and nonempty ADS bytes'
    Write-Host "Recursive F6 fixture: source=$source; target=$targetDir"
    return [pscustomobject]@{
        Leaf=$leaf
        SourceInventory=(ConvertTo-Json -InputObject $s -Depth 8 -Compress)
        TargetInventory=(ConvertTo-Json -InputObject $t -Depth 8 -Compress)
    }
}

function Assert-RecursiveTargetVolume {
    $volume = Get-AdsFixtureVolume -Drive $script:recursiveTargetDir.Substring(0,1)
    Assert-True ($volume.UniqueId -eq $script:recursiveTargetVolumeId -and $volume.FileSystem -eq 'NTFS') 'Authorized second NTFS volume unchanged'
    Assert-AdsOrdinaryDirectory -Path $script:recursiveTargetDir
}

function Invoke-CrossVolumeRecursiveRefusal {
    param($Fixture)
    $pidOfTest = [uint32]$process.Id
    Assert-True ((Read-PanelPath) -ceq $source) 'Source panel identity verified'
    Send-Keys '{TAB}'
    Go-ToPath $script:recursiveTargetDir
    Assert-True ((Read-PanelPath) -ceq $script:recursiveTargetDir) 'Target panel identity verified'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $source) 'Returned to source panel'
    Focus-DirectoryRow -Name 'tree'
    Assert-True ((Read-FocusedFullname) -ceq (Join-Path $source 'tree')) 'Exact selected source directory'
    Assert-RecursiveTargetVolume
    Assert-RecursiveFixtureUnchanged -Fixture $Fixture
    Send-Keys '{F6}'
    Wait-Until {
        [SalamanderGuiNative]::FindLegacyModal($mainWindowHandle, $pidOfTest, 'Move/Rename') -ne [IntPtr]::Zero
    } 'owned legacy Move/Rename dialog'
    $confirmation = [SalamanderGuiNative]::FindLegacyModal($mainWindowHandle, $pidOfTest, 'Move/Rename')
    Assert-RecursiveTargetVolume
    [SalamanderGuiNative]::ConfirmVerifiedRecursiveMove(
        $mainWindowHandle, $pidOfTest, $confirmation, 'tree', ($script:recursiveTargetDir + '\'))
    Wait-Until {
        [SalamanderGuiNative]::FindLegacyModal($mainWindowHandle, $pidOfTest, 'Unicode directory transfer') -ne [IntPtr]::Zero
    } 'specific recursive Unicode preflight refusal'
    $warning = [SalamanderGuiNative]::FindLegacyModal($mainWindowHandle, $pidOfTest, 'Unicode directory transfer')
    $detail = [SalamanderGuiNative]::ReadCrossVolumeAdsDialogText($warning, $mainWindowHandle, $pidOfTest)
    Write-Host "Recursive F6 refusal: $detail"
    Assert-True ($detail.Contains('The selected directory contains a name that the legacy transfer engine cannot represent safely:', [StringComparison]::Ordinal) -and
        $detail.Contains($Fixture.Leaf, [StringComparison]::Ordinal) -and
        $detail.Contains('No transfer was started. Recursive Unicode transfers require the native worker.', [StringComparison]::Ordinal)) 'Specific refusal preserves original Unicode child identity'
    Assert-RecursiveTargetVolume
    Assert-RecursiveFixtureUnchanged -Fixture $Fixture
    [SalamanderGuiNative]::PostVerifiedRecursiveRefusalClose($warning, $mainWindowHandle, $pidOfTest, $detail)
    Wait-Until {
        -not [SalamanderGuiNative]::IsWindow($warning) -and
            [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle) -and -not (Get-TestDialog)
    } 'recursive refusal dismissed and main window enabled'
    Assert-RecursiveTargetVolume
    Assert-RecursiveFixtureUnchanged -Fixture $Fixture
    Write-Host 'PASS: physical cross-volume recursive F6 fail-closed safety'
}

function Remove-CrossVolumeRecursiveTarget {
    param($Fixture)
    if ($null -eq $Fixture -or $script:recursiveTargetDir -notmatch '^[A-Za-z]:\\OpenSal-Recursive-[0-9a-f]{32}$') {
        throw 'Refusing cleanup of unverified recursive F6 target.'
    }
    Assert-RecursiveTargetVolume
    Assert-RecursiveFixtureUnchanged -Fixture $Fixture
    [IO.File]::Delete((Join-Path $script:recursiveTargetDir 'tree\Marker.txt'))
    [IO.Directory]::Delete((Join-Path $script:recursiveTargetDir 'tree'), $false)
    [IO.Directory]::Delete($script:recursiveTargetDir, $false)
    Write-Host 'PASS: authorized recursive F6 target fixture cleaned without recursive deletion'
}

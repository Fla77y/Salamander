#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
# Separate positive F6 acceptance case. The legacy refusal case remains unchanged.

function Initialize-CrossVolumeRecursiveMoveFixture {
    $fixture = Initialize-CrossVolumeRecursiveFixture
    # Reuse the identical verified source bytes and stream fixture, but arrange
    # a fresh destination tree for the first native recursive transfer milestone.
    Assert-RecursiveTargetVolume
    Assert-RecursiveFixtureUnchanged -Fixture $fixture
    [IO.File]::Delete((Join-Path $script:recursiveTargetDir 'tree\Marker.txt'))
    [IO.Directory]::Delete((Join-Path $script:recursiveTargetDir 'tree'), $false)
    $fixture.TargetInventory = ConvertTo-Json -InputObject @() -Depth 8 -Compress
    Assert-RecursiveFixtureUnchanged -Fixture $fixture
    Write-Host 'PASS: fresh destination tree does not exist'
    return $fixture
}

function Assert-RecursiveMoveCompleted {
    param($Fixture)
    Assert-RecursiveTargetVolume
    Assert-True (-not (Test-Path -LiteralPath (Join-Path $source 'tree'))) 'Source tree removed'
    $sourceNow = ConvertTo-Json -InputObject @(Get-RecursiveFixtureInventory -Directory $source) -Depth 8 -Compress
    Assert-True ($sourceNow -ceq (ConvertTo-Json -InputObject @() -Depth 8 -Compress)) 'Source parent contains no residual entries'
    $targetNow = ConvertTo-Json -InputObject @(Get-RecursiveFixtureInventory -Directory $script:recursiveTargetDir) -Depth 8 -Compress
    if ($targetNow -cne $Fixture.SourceInventory) {
        Write-Host "Expected destination inventory: $($Fixture.SourceInventory)"
        Write-Host "Actual destination inventory: $targetNow"
        throw 'Recursive F6 target inventory differs from the original source.'
    }
    Write-Host 'PASS: exact moved tree names, directories, lengths, SHA256 and all stream names, lengths and hashes'
}

function Invoke-CrossVolumeRecursiveMove {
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
        $warning = [SalamanderGuiNative]::FindLegacyModal($mainWindowHandle, $pidOfTest, 'Unicode directory transfer')
        if ($warning -ne [IntPtr]::Zero) {
            $detail = [SalamanderGuiNative]::ReadCrossVolumeAdsDialogText($warning, $mainWindowHandle, $pidOfTest)
            Write-Host "Recursive F6 refusal: $detail"
            Assert-RecursiveTargetVolume
            Assert-RecursiveFixtureUnchanged -Fixture $Fixture
            if ($detail.Contains($Fixture.Leaf, [StringComparison]::Ordinal) -and
                $detail.Contains('No transfer was started. Recursive Unicode transfers require the native worker.', [StringComparison]::Ordinal)) {
                throw 'Expected positive recursive UTF-16 F6 transfer, but the product still refuses it before mutation.'
            }
            throw 'Unexpected recursive Unicode transfer warning.'
        }
        [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle) -and -not (Get-TestDialog) -and
            -not (Test-Path -LiteralPath (Join-Path $source 'tree')) -and
            (Test-Path -LiteralPath (Join-Path $script:recursiveTargetDir 'tree') -PathType Container)
    } 'successful recursive UTF-16 F6 transfer' -TimeoutSecondsOverride 60
    Assert-RecursiveMoveCompleted -Fixture $Fixture
    Write-Host 'PASS: physical cross-volume recursive UTF-16 F6 move'
}

function Remove-CrossVolumeRecursiveMoveTarget {
    param($Fixture)
    if ($null -eq $Fixture -or $script:recursiveTargetDir -notmatch '^[A-Za-z]:\\OpenSal-Recursive-[0-9a-f]{32}$') {
        throw 'Refusing cleanup of unverified recursive F6 target.'
    }
    Assert-RecursiveMoveCompleted -Fixture $Fixture
    # Explicit, inventory-verified file and directory names only.
    [IO.File]::Delete((Join-Path $script:recursiveTargetDir ('tree\' + $Fixture.Leaf)))
    [IO.File]::Delete((Join-Path $script:recursiveTargetDir 'tree\ASCII.txt'))
    [IO.Directory]::Delete((Join-Path $script:recursiveTargetDir 'tree\empty'), $false)
    [IO.Directory]::Delete((Join-Path $script:recursiveTargetDir 'tree'), $false)
    [IO.Directory]::Delete($script:recursiveTargetDir, $false)
    Write-Host 'PASS: authorized recursive F6 target fixture cleaned without recursive deletion'
}

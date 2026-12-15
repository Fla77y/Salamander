#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
# Real 7-Zip SPL host baseline, using the archive GUI driver's verified
# process, clipboard, panel and native copy-dialog helpers.
function Initialize-SevenZipHostFixture {
    if ($root -match '[^\x20-\x7e]' -or $root.Length -ge 200) {
        throw '7-Zip host baseline requires a short ASCII temporary path.'
    }
    $module = Join-Path (Split-Path -Parent $SalamanderExe) 'plugins\7zip\7zip.spl'
    if (-not (Test-Path -LiteralPath $module -PathType Leaf)) { throw "Missing built 7-Zip plugin: $module" }
    if (-not (Test-Path -LiteralPath $ZipHostSevenZip -PathType Leaf)) { throw 'Missing independent 7-Zip fixture tool.' }
    $null = [IO.Directory]::CreateDirectory($destination)
    $seed = [IO.Directory]::CreateDirectory((Join-Path $root '7z-input')).FullName
    $keep = Join-Path $seed 'keep.txt'
    $payloadPath = Join-Path $seed 'payload.txt'
    [IO.File]::WriteAllText($keep, ('UNSELECTED-0123456789' * 256), [Text.Encoding]::ASCII)
    [IO.File]::WriteAllText($payloadPath, ('SELECTED-abcdef98765' * 1024), [Text.Encoding]::ASCII)
    $archive = Join-Path $source 'fixture.7z'
    $null = Invoke-ZipHostFixtureTool -Arguments @('a','-t7z','-m0=LZMA2','-bd','-y',$archive,'keep.txt','payload.txt') -Directory $seed
    $null = Invoke-ZipHostFixtureTool -Arguments @('t','-bd',$archive) -Directory $seed
    $listing = Invoke-ZipHostFixtureTool -Arguments @('l','-slt',$archive) -Directory $seed
    $parts = @($listing -split '(?m)^----------\r?$')
    if ($parts.Count -ne 2) { throw 'Independent 7-Zip listing not recognized.' }
    $members = @([regex]::Matches($parts[1], '(?m)^Path = ([^\r\n]+)') | ForEach-Object { $_.Groups[1].Value })
    Assert-True ($members.Count -eq 2 -and (($members | Sort-Object) -join [char]0) -ceq (@('keep.txt','payload.txt') -join [char]0)) 'Independent 7z fixture contains exactly two distinct members'
    $hashes = [ordered]@{}
    foreach ($name in @('keep.txt','payload.txt')) {
        $hashes[$name] = (Get-FileHash -LiteralPath (Join-Path $seed $name) -Algorithm SHA256).Hash
    }
    Assert-True ($hashes['keep.txt'] -cne $hashes['payload.txt']) 'Independent 7z member payloads differ'
    [pscustomobject]@{
        Archive = $archive
        ArchiveHash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash
        Seed = $seed
        Hashes = $hashes
        Plugin = [IO.Path]::GetFullPath($module)
    }
}

function Test-SevenZipHost {
    param([Parameter(Mandatory)]$Fixture)
    Assert-True ((Read-PanelPath) -ceq $source) '7z source panel path'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $destination) '7z destination panel path'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $source) '7z source panel active'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq 'fixture.7z') 'Exact 7z fixture selected'
    Assert-True ((Read-FocusedFullname) -ceq $Fixture.Archive) 'Exact 7z source archive identity'
    Send-Keys '{ENTER}'
    Wait-Until {
        if ($process.HasExited) { throw 'Salamander exited opening 7z fixture.' }
        if (Get-TestDialog) { throw "7z open displayed a dialog: $(Get-TestDialog)" }
        (Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive
    } '7z archive panel path'
    $process.Refresh()
    Assert-True (@($process.Modules | Where-Object {
        [string]::Equals($_.FileName, $Fixture.Plugin, [StringComparison]::OrdinalIgnoreCase)
    }).Count -eq 1) 'Exact built 7-Zip SPL loaded in host PID'
    # Prove both actual displayed member identities without selecting both.
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq 'payload.txt') 'Exact selected 7z member'
    Send-Keys '{UP}'
    Assert-True ((Read-FocusedFilename) -ceq 'keep.txt') 'Distinct unselected 7z member visible'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq 'payload.txt') 'Exact 7z member before copy'
    Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Exact 7z archive panel before copy'
    Assert-True (@(Get-ChildItem -LiteralPath $destination -Force).Count -eq 0) 'Fresh empty 7z extraction destination'
    [SalamanderGuiNative]::PostVerifiedLargeCopyCommand($mainWindowHandle, [uint32]$process.Id)
    if ($SevenZipHostCase -eq 'Cancel') {
        Wait-Until {
            if ($process.HasExited) { throw 'Salamander exited before 7z copy cancellation.' }
            [ZipHostDialogs]::TryCancelCopy($mainWindowHandle, [uint32]$process.Id, $destination)
        } 'verified 7z extraction dialog cancelled before copying'
        Wait-Until {
            if ($process.HasExited) { throw 'Salamander exited after 7z cancellation.' }
            [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle) -and -not (Get-TestDialog)
        } '7z copy dialog closed after cancellation'
        Wait-ForGuiResponsive
        Assert-True (@(Get-ChildItem -LiteralPath $destination -Force).Count -eq 0) '7z cancellation left target empty'
    }
    else {
        Wait-Until {
            if ($process.HasExited) { throw 'Salamander exited before 7z copy confirmation.' }
            [ZipHostDialogs]::TryConfirm($mainWindowHandle, [uint32]$process.Id, $false, $destination, '')
        } 'verified 7z archive copy dialog with exact member and target'
        $target = Join-Path $destination 'payload.txt'
        Wait-Until {
            if ($process.HasExited) { throw 'Salamander exited during 7z extraction.' }
            if (-not [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle)) { return $false }
            if (Get-TestDialog) { throw "7z extraction displayed a dialog: $(Get-TestDialog)" }
            if (-not (Test-Path -LiteralPath $target -PathType Leaf)) { return $false }
            try { (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ceq $Fixture.Hashes['payload.txt'] }
            catch [IO.IOException] { return $false }
        } '7z selected member extraction with exact SHA-256' -TimeoutSecondsOverride 60
        Wait-ForGuiResponsive
        $entries = @(Get-ChildItem -LiteralPath $destination -Force)
        Assert-True ($entries.Count -eq 1 -and $entries[0].Name -ceq 'payload.txt' -and -not $entries[0].PSIsContainer) 'Only selected 7z member extracted'
        Assert-True ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ceq $Fixture.Hashes['payload.txt']) 'Final 7z output bytes match independent fixture'
    }
    Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) '7z archive remains open after operation'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Archive -Algorithm SHA256).Hash -ceq $Fixture.ArchiveHash) '7z source archive unchanged'
    foreach ($name in @('keep.txt','payload.txt')) {
        Assert-True ((Get-FileHash -LiteralPath (Join-Path $Fixture.Seed $name) -Algorithm SHA256).Hash -ceq $Fixture.Hashes[$name]) "Independent original 7z member unchanged: $name"
    }
    Write-Host "PASS: real 7-Zip plugin $SevenZipHostCase with exact member identity and SHA-256 integrity."
}

# Additive RED/GREEN cases: exact UTF-16 names and internal archive paths
# exceeding MAX_PATH. The existing Extract and Cancel baseline is unchanged.
function Initialize-SevenZipPathFixture {
    if ($root -match '[^\x20-\x7e]' -or $root.Length -ge 200) { throw '7-Zip path regression requires a short ASCII temporary root.' }
    $module = Join-Path (Split-Path -Parent $SalamanderExe) 'plugins\7zip\7zip.spl'
    if (-not (Test-Path -LiteralPath $module -PathType Leaf)) { throw "Missing built 7-Zip plugin: $module" }
    if (-not (Test-Path -LiteralPath $ZipHostSevenZip -PathType Leaf)) { throw 'Missing independent 7-Zip fixture tool.' }
    $null = [IO.Directory]::CreateDirectory($destination)
    $seed = [IO.Directory]::CreateDirectory((Join-Path $root '7z-path-input')).FullName
    $reference = [IO.Directory]::CreateDirectory((Join-Path $root '7z-path-reference')).FullName
    $isLong = $SevenZipHostCase -in @('LongPath','UnicodeLongPath')
    $isUnicode = $SevenZipHostCase -in @('UnicodePath','UnicodeLongPath','UnicodeDirectory','UnicodeDirectoryMerge')
    $unicode = ([string][char]0x4E2D + [string][char]0x6587 + [char]::ConvertFromUtf32(0x1F680))
    $directories = @(
        if ($isLong) {
            foreach ($i in 1..4) { "a-level$i-" + ('a' * 80) + $(if ($isUnicode) { $unicode }) }
        }
        else { 'a-unicode-' + $unicode }
    )
    $leaf = if ($isUnicode) { 'payload-' + $unicode + '.txt' } else { 'payload.txt' }
    $relative = ($directories -join '\') + '\' + $leaf
    Assert-True (($relative.Length -gt 260) -eq $isLong) '7z internal file path matches intended length class'
    if ($isLong) { Assert-True (($directories -join '\').Length -gt 260) '7z internal parent directory exceeds MAX_PATH' }
    $parent = [IO.Directory]::CreateDirectory((Join-Path $seed ($directories -join '\'))).FullName
    [IO.File]::WriteAllText((Join-Path $parent $leaf), 'selected 7z path regression payload', [Text.Encoding]::ASCII)
    $emptyRelative = $null
    if ($SevenZipHostCase -in @('UnicodeDirectory','UnicodeDirectoryMerge')) {
        $emptyRelative = $directories[0] + '\empty-' + $unicode
        $null = [IO.Directory]::CreateDirectory((Join-Path $seed $emptyRelative))
    }
    [IO.File]::WriteAllText((Join-Path $seed 'keep.txt'), 'unselected root control', [Text.Encoding]::ASCII)
    $archive = Join-Path $source 'fixture.7z'
    $null = Invoke-ZipHostFixtureTool -Arguments @('a','-t7z','-m0=LZMA2','-bd','-y',$archive,'keep.txt',$directories[0]) -Directory $seed
    $null = Invoke-ZipHostFixtureTool -Arguments @('t','-bd',$archive) -Directory $seed
    # Check the independent unpacked tree through .NET Unicode paths, not
    # console code-page dependent output from the external 7z listing.
    $null = Invoke-ZipHostFixtureTool -Arguments @('x','-bd','-y',"-o$reference",$archive) -Directory $seed
    $expectedEntries = @('keep.txt', $relative)
    for ($i = 1; $i -le $directories.Count; $i++) { $expectedEntries += ($directories[0..($i - 1)] -join '\') }
    if ($emptyRelative) { $expectedEntries += $emptyRelative }
    $actualEntries = @([IO.Directory]::EnumerateFileSystemEntries($reference, '*', [IO.SearchOption]::AllDirectories) |
        ForEach-Object { [IO.Path]::GetRelativePath($reference, $_) })
    Assert-True ((($actualEntries | Sort-Object -CaseSensitive) -join [char]0) -ceq
        (($expectedEntries | Sort-Object -CaseSensitive) -join [char]0)) 'Independent 7z extracted tree has exact expected names'
    $hashes = [ordered]@{}
    foreach ($name in @('keep.txt', $relative)) {
        $hashes[$name] = (Get-FileHash -LiteralPath (Join-Path $seed $name) -Algorithm SHA256).Hash
        Assert-True ((Get-FileHash -LiteralPath (Join-Path $reference $name) -Algorithm SHA256).Hash -ceq $hashes[$name]) "Independent 7z reference bytes match: $name"
    }
    Assert-True ($hashes['keep.txt'] -cne $hashes[$relative]) '7z path fixture control and selected bytes differ'
    [pscustomobject]@{
        Archive = $archive
        ArchiveHash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash
        Seed = $seed
        Plugin = [IO.Path]::GetFullPath($module)
        Directories = $directories
        Leaf = $leaf
        Relative = $relative
        EmptyRelative = $emptyRelative
        Hashes = $hashes
    }
}

function Test-SevenZipDirectoryHost {
    param([Parameter(Mandatory)]$Fixture)
    Assert-True ((Read-PanelPath) -ceq $source) '7z directory source panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $destination) '7z directory destination panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $source) '7z directory source panel active'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFullname) -ceq $Fixture.Archive) 'Exact 7z directory fixture selected'
    Send-Keys '{ENTER}'
    Wait-Until {
        if ($process.HasExited) { throw 'Salamander exited opening the 7z directory fixture.' }
        if (Get-TestDialog) { throw "Unexpected 7z directory fixture dialog: $(Get-TestDialog)" }
        (Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive
    } '7z directory fixture archive open'
    $process.Refresh()
    Assert-True (@($process.Modules | Where-Object {
        [string]::Equals($_.FileName, $Fixture.Plugin, [StringComparison]::OrdinalIgnoreCase)
    }).Count -eq 1) 'Exact built 7-Zip SPL loaded for directory extraction'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq 'keep.txt') 'Unselected root control is visible'
    Send-Keys '{UP}'
    $directory = $Fixture.Directories[0]
    Assert-True ((Read-FocusedFilename) -ceq $directory) 'Exact Unicode directory selected'
    Assert-True (@(Get-ChildItem -LiteralPath $destination -Force).Count -eq 0) 'Fresh 7z directory extraction target'
    [SalamanderGuiNative]::PostVerifiedLargeCopyCommand($mainWindowHandle, [uint32]$process.Id)
    Wait-Until {
        if ($process.HasExited) { throw 'Salamander exited before 7z directory confirmation.' }
        [ZipHostDialogs]::TryConfirm($mainWindowHandle, [uint32]$process.Id, $false, $destination, '', $directory)
    } 'verified native 7z copy dialog for selected Unicode directory'
    $target = Join-Path $destination $Fixture.Relative
    Wait-Until {
        if ($process.HasExited) { throw 'Salamander exited during 7z directory extraction.' }
        if (-not [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle)) { return $false }
        if (Get-TestDialog) { throw "Unexpected 7z directory extraction dialog: $(Get-TestDialog)" }
        if (-not (Test-Path -LiteralPath $target -PathType Leaf)) { return $false }
        try { (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ceq $Fixture.Hashes[$Fixture.Relative] }
        catch [IO.IOException] { return $false }
    } '7z selected directory extraction with exact payload hash' -TimeoutSecondsOverride 60
    Wait-ForGuiResponsive
    $entries = @([IO.Directory]::EnumerateFileSystemEntries($destination, '*', [IO.SearchOption]::AllDirectories) |
        ForEach-Object { [IO.Path]::GetRelativePath($destination, $_) })
    $expected = @($directory, $Fixture.EmptyRelative, $Fixture.Relative)
    Assert-True ((($entries | Sort-Object -CaseSensitive) -join [char]0) -ceq
        (($expected | Sort-Object -CaseSensitive) -join [char]0)) 'Only the exact selected Unicode directory tree was extracted'
    Assert-True (Test-Path -LiteralPath (Join-Path $destination $Fixture.EmptyRelative) -PathType Container) 'Empty Unicode subdirectory restored'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Archive -Algorithm SHA256).Hash -ceq $Fixture.ArchiveHash) '7z source archive unchanged after directory extraction'
    Write-Host 'PASS: real 7-Zip F5 directory extraction preserves Unicode, an empty directory, and exact file bytes.'
}

# New positive regression, deliberately separate from fresh-directory
# extraction and individual file-overwrite cases.
function Initialize-SevenZipDirectoryMergeFixture {
    $fixture = Initialize-SevenZipPathFixture
    $existing = Join-Path $destination $fixture.Directories[0]
    [void][IO.Directory]::CreateDirectory($existing)
    $guardRelative = $fixture.Directories[0] + '\preexisting-guard.txt'
    $guard = Join-Path $destination $guardRelative
    [IO.File]::WriteAllText($guard, 'existing target guard; not an archive member', [Text.Encoding]::ASCII)
    Assert-True (-not (Test-Path -LiteralPath (Join-Path $destination $fixture.Relative))) 'Merge incoming file absent before operation'
    Assert-True (-not (Test-Path -LiteralPath (Join-Path $destination $fixture.EmptyRelative))) 'Merge incoming empty directory absent before operation'
    $fixture | Add-Member -NotePropertyName GuardRelative -NotePropertyValue $guardRelative
    $fixture | Add-Member -NotePropertyName Guard -NotePropertyValue $guard
    $fixture | Add-Member -NotePropertyName GuardHash -NotePropertyValue (Get-FileHash -LiteralPath $guard -Algorithm SHA256).Hash
    return $fixture
}

function Test-SevenZipDirectoryMergeHost {
    param([Parameter(Mandatory)]$Fixture)
    Assert-True ((Read-PanelPath) -ceq $source) '7z directory source panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $destination) '7z directory destination panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $source) '7z directory source panel active'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFullname) -ceq $Fixture.Archive) 'Exact 7z directory fixture selected'
    Send-Keys '{ENTER}'
    Wait-Until {
        if ($process.HasExited) { throw 'Salamander exited opening the 7z directory fixture.' }
        if (Get-TestDialog) { throw "Unexpected 7z directory fixture dialog: $(Get-TestDialog)" }
        (Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive
    } '7z directory fixture archive open'
    $process.Refresh()
    Assert-True (@($process.Modules | Where-Object {
        [string]::Equals($_.FileName, $Fixture.Plugin, [StringComparison]::OrdinalIgnoreCase)
    }).Count -eq 1) 'Exact built 7-Zip SPL loaded for directory extraction'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq 'keep.txt') 'Unselected root control is visible'
    Send-Keys '{UP}'
    $directory = $Fixture.Directories[0]
    Assert-True ((Read-FocusedFilename) -ceq $directory) 'Exact Unicode directory selected'
    $before = @([IO.Directory]::EnumerateFileSystemEntries($destination, '*', [IO.SearchOption]::AllDirectories) |
        ForEach-Object { [IO.Path]::GetRelativePath($destination, $_) })
    $expectedBefore = @($directory, $Fixture.GuardRelative)
    Assert-True ((($before | Sort-Object -CaseSensitive) -join [char]0) -ceq
        (($expectedBefore | Sort-Object -CaseSensitive) -join [char]0)) 'Existing destination contains only directory and guard'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Guard -Algorithm SHA256).Hash -ceq $Fixture.GuardHash) 'Existing target guard intact before F5'
    Write-Host "7z merge precondition: existing Unicode directory and guard, incoming leaf absent."
    try {
        [SalamanderGuiNative]::PostVerifiedLargeCopyCommand($mainWindowHandle, [uint32]$process.Id)
        Wait-Until {
            if ($process.HasExited) { throw 'Salamander exited before 7z directory confirmation.' }
            [ZipHostDialogs]::TryConfirm($mainWindowHandle, [uint32]$process.Id, $false, $destination, '', $directory)
        } 'verified native 7z copy dialog for selected Unicode directory'
        $target = Join-Path $destination $Fixture.Relative
        Wait-Until {
            if ($process.HasExited) { throw 'Salamander exited during 7z directory extraction.' }
            $errorText = [ZipHostDialogs]::ArchiveCopyError($mainWindowHandle, [uint32]$process.Id)
            if ($errorText) { throw "Archive copy error merging existing Unicode directory: $errorText" }
            if (-not [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle)) { return $false }
            $dialog = Get-TestDialog
            if ($dialog) {
                # Normal copy progress can open between the Enabled and dialog polls.
                if ($dialog -clike 'Copy | *' -and
                    [ZipHostDialogs]::IsOnlyArchiveCopyProgress($mainWindowHandle, [uint32]$process.Id)) {
                    return $false
                }
                # The exact observed progress popup may have closed during enumeration.
                # Recheck the live state, and never pass on this iteration.
                if ($dialog -ceq 'Copy | Total: | Cancel' -and
                    [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle) -and -not (Get-TestDialog)) {
                    return $false
                }
                throw "Unexpected 7z directory extraction dialog: $dialog"
            }
            if ([ZipHostDialogs]::IsOnlyArchiveCopyProgress($mainWindowHandle, [uint32]$process.Id)) { return $false }
            if (-not (Test-Path -LiteralPath $target -PathType Leaf)) { return $false }
            try { (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ceq $Fixture.Hashes[$Fixture.Relative] }
            catch [IO.IOException] { return $false }
        } '7z selected directory extraction with exact payload hash' -TimeoutSecondsOverride 60
        Wait-ForGuiResponsive
        $entries = @([IO.Directory]::EnumerateFileSystemEntries($destination, '*', [IO.SearchOption]::AllDirectories) |
            ForEach-Object { [IO.Path]::GetRelativePath($destination, $_) })
        $expected = @($directory, $Fixture.EmptyRelative, $Fixture.Relative, $Fixture.GuardRelative)
        Assert-True ((($entries | Sort-Object -CaseSensitive) -join [char]0) -ceq
            (($expected | Sort-Object -CaseSensitive) -join [char]0)) 'Merged Unicode tree and original guard are the exact target inventory'
        Assert-True (Test-Path -LiteralPath (Join-Path $destination $Fixture.EmptyRelative) -PathType Container) 'Empty Unicode subdirectory restored'
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Archive -Algorithm SHA256).Hash -ceq $Fixture.ArchiveHash) '7z source archive unchanged after directory extraction'
        Assert-True ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ceq $Fixture.Hashes[$Fixture.Relative]) 'Merged output matches independent payload'
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Guard -Algorithm SHA256).Hash -ceq $Fixture.GuardHash) 'Existing target guard preserved byte-for-byte'
        foreach ($name in @('keep.txt', $Fixture.Relative)) {
            Assert-True ((Get-FileHash -LiteralPath (Join-Path $Fixture.Seed $name) -Algorithm SHA256).Hash -ceq $Fixture.Hashes[$name]) "Independent seed unchanged: $name"
        }
        Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Archive remains open after directory merge'
        Write-Host 'PASS: real 7-Zip F5 merge into existing Unicode directory preserves guard, empty subdirectory and exact payload.'
    }
    finally {
        try {
            $after = @([IO.Directory]::EnumerateFileSystemEntries($destination, '*', [IO.SearchOption]::AllDirectories) |
                ForEach-Object { [IO.Path]::GetRelativePath($destination, $_) })
            Write-Host "7z merge target inventory: $($after -join '; ')"
            if (Test-Path -LiteralPath $Fixture.Guard -PathType Leaf) {
                Write-Host "7z merge guard SHA256: $((Get-FileHash -LiteralPath $Fixture.Guard -Algorithm SHA256).Hash); expected=$($Fixture.GuardHash)"
            }
            else { Write-Warning '7z merge target guard missing.' }
        }
        catch { Write-Warning "7z merge evidence unavailable: $($_.Exception.Message)" }
    }
}

function Test-SevenZipPathHost {
    param([Parameter(Mandatory)]$Fixture)
    Assert-True ((Read-PanelPath) -ceq $source) '7z path source panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $destination) '7z path destination panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $source) '7z path source panel active'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq 'fixture.7z') 'Exact 7z path fixture selected'
    Assert-True ((Read-FocusedFullname) -ceq $Fixture.Archive) 'Exact 7z path archive identity'
    Send-Keys '{ENTER}'
    Wait-Until {
        if ($process.HasExited) { throw 'Salamander exited opening 7z path fixture.' }
        $dialog = Get-TestDialog
        if ($dialog) { throw "7z path listing displayed an unexpected dialog: $dialog" }
        (Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive
    } '7z path archive panel'
    $process.Refresh()
    Assert-True (@($process.Modules | Where-Object {
        [string]::Equals($_.FileName, $Fixture.Plugin, [StringComparison]::OrdinalIgnoreCase)
    }).Count -eq 1) 'Exact built 7-Zip SPL loaded for path regression'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq 'keep.txt') 'Unselected root control is visible'
    Send-Keys '{UP}'
    $expectedPanel = $Fixture.Archive
    for ($i = 0; $i -lt $Fixture.Directories.Count; $i++) {
        if ($i -gt 0) { Send-Keys '{END}' }
        $name = $Fixture.Directories[$i]
        Assert-True ((Read-FocusedFilename) -ceq $name) "Exact 7z directory row at depth $($i + 1)"
        Send-Keys '{ENTER}'
        $expectedPanel += '\' + $name
        Wait-Until {
            if ($process.HasExited) { throw 'Salamander exited navigating 7z path fixture.' }
            $dialog = Get-TestDialog
            if ($dialog) { throw "7z path navigation displayed an unexpected dialog: $dialog" }
            (Read-PanelPath).TrimEnd([char]92) -ceq $expectedPanel
        } "exact 7z archive panel at depth $($i + 1)"
    }
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq $Fixture.Leaf) 'Exact selected 7z member name at deepest level'
    Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $expectedPanel) 'Exact 7z internal parent path before copy'
    Assert-True (@(Get-ChildItem -LiteralPath $destination -Force).Count -eq 0) 'Fresh empty 7z path extraction destination'
    [SalamanderGuiNative]::PostVerifiedLargeCopyCommand($mainWindowHandle, [uint32]$process.Id)
    Wait-Until {
        if ($process.HasExited) { throw 'Salamander exited before 7z path copy confirmation.' }
        [ZipHostDialogs]::TryConfirm($mainWindowHandle, [uint32]$process.Id, $false, $destination, '', $Fixture.Leaf)
    } 'verified native 7z path copy dialog'
    $target = Join-Path $destination $Fixture.Leaf
    Wait-Until {
        if ($process.HasExited) { throw 'Salamander exited during 7z path extraction.' }
        if (-not [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle)) { return $false }
        $dialog = Get-TestDialog
        if ($dialog) {
            # Normal progress can open between the Enabled and dialog polls.
            if ($dialog -clike 'Copy | *' -and
                [ZipHostDialogs]::IsOnlyArchiveCopyProgress($mainWindowHandle, [uint32]$process.Id)) {
                return $false
            }
            # The exact observed popup may have closed during enumeration.
            # Recheck the live state, and never pass on this iteration.
            if ($dialog -ceq 'Copy | Total: | Cancel' -and
                [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle) -and -not (Get-TestDialog)) {
                return $false
            }
            throw "7z path extraction displayed an unexpected dialog: $dialog"
        }
        if ([ZipHostDialogs]::IsOnlyArchiveCopyProgress($mainWindowHandle, [uint32]$process.Id)) { return $false }
        if (-not (Test-Path -LiteralPath $target -PathType Leaf)) { return $false }
        try { (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ceq $Fixture.Hashes[$Fixture.Relative] }
        catch [IO.IOException] { return $false }
    } '7z path selected member extraction with exact SHA-256' -TimeoutSecondsOverride 60
    Wait-ForGuiResponsive
    $entries = @(Get-ChildItem -LiteralPath $destination -Force)
    Assert-True ($entries.Count -eq 1 -and $entries[0].Name -ceq $Fixture.Leaf -and -not $entries[0].PSIsContainer) 'Only exact selected 7z path member extracted'
    Assert-True ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ceq $Fixture.Hashes[$Fixture.Relative]) '7z path output bytes match independent fixture'
    Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $expectedPanel) 'Exact 7z path archive panel remains open after extraction'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Archive -Algorithm SHA256).Hash -ceq $Fixture.ArchiveHash) '7z path source archive unchanged'
    foreach ($name in @('keep.txt', $Fixture.Relative)) {
        Assert-True ((Get-FileHash -LiteralPath (Join-Path $Fixture.Seed $name) -Algorithm SHA256).Hash -ceq $Fixture.Hashes[$name]) "Independent 7z path source member unchanged: $name"
    }
    Write-Host "PASS: real 7-Zip plugin $SevenZipHostCase with exact archive navigation and extraction."
}

# Separate real F5 collision cases. The original six cases remain unchanged.
function Initialize-SevenZipOverwriteFixture {
    if ($root -match '[^\x20-\x7e]' -or $root.Length -ge 200) { throw '7z overwrite requires a short ASCII temporary root.' }
    $module = Join-Path (Split-Path -Parent $SalamanderExe) 'plugins\7zip\7zip.spl'
    if (-not (Test-Path -LiteralPath $module -PathType Leaf)) { throw "Missing built 7-Zip plugin: $module" }
    if (-not (Test-Path -LiteralPath $ZipHostSevenZip -PathType Leaf)) { throw 'Missing independent 7-Zip fixture tool.' }
    $null = [IO.Directory]::CreateDirectory($destination)
    $seed = [IO.Directory]::CreateDirectory((Join-Path $root '7z-overwrite-input')).FullName
    $reference = [IO.Directory]::CreateDirectory((Join-Path $root '7z-overwrite-reference')).FullName
    $leaf = [string][char]0x4E2D + [string][char]0x6587 + [char]::ConvertFromUtf32(0x1F680) + '.txt'
    $incoming = Join-Path $seed $leaf
    $target = Join-Path $destination $leaf
    $guard = Join-Path $root 'overwrite-guard.txt'
    [IO.File]::WriteAllText($incoming, 'Independent archive payload', [Text.Encoding]::ASCII)
    [IO.File]::WriteAllText($target, 'Original existing destination content', [Text.Encoding]::ASCII)
    [IO.File]::WriteAllText($guard, 'Independent guard', [Text.Encoding]::ASCII)
    $archive = Join-Path $source 'fixture.7z'
    $null = Invoke-ZipHostFixtureTool -Arguments @('a','-t7z','-m0=LZMA2','-bd','-y',$archive,$leaf) -Directory $seed
    $null = Invoke-ZipHostFixtureTool -Arguments @('t','-bd',$archive) -Directory $seed
    $null = Invoke-ZipHostFixtureTool -Arguments @('x','-bd','-y',"-o$reference",$archive) -Directory $seed
    $entries = @(Get-ChildItem -LiteralPath $reference -Force)
    Assert-True ($entries.Count -eq 1 -and $entries[0].Name -ceq $leaf -and -not $entries[0].PSIsContainer) 'Independent 7z reference member identity'
    $newHash = (Get-FileHash -LiteralPath $incoming -Algorithm SHA256).Hash
    $oldHash = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
    Assert-True ($newHash -cne $oldHash -and (Get-FileHash -LiteralPath (Join-Path $reference $leaf) -Algorithm SHA256).Hash -ceq $newHash) 'Independent archive and old target hashes differ'
    [pscustomobject]@{
        Archive = $archive; ArchiveHash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash
        Plugin = [IO.Path]::GetFullPath($module); Leaf = $leaf; Incoming = $incoming
        Target = $target; OldHash = $oldHash; NewHash = $newHash
        Guard = $guard; GuardHash = (Get-FileHash -LiteralPath $guard -Algorithm SHA256).Hash
    }
}

function Write-SevenZipOverwriteEvidence {
    param([Parameter(Mandatory)]$Fixture, [string]$Phase)
    Write-Host "7z overwrite evidence: $Phase; expected old=$($Fixture.OldHash); incoming=$($Fixture.NewHash)"
    try {
        foreach ($entry in @(Get-ChildItem -LiteralPath $destination -Force)) {
            Write-Host "  target entry: $($entry.Name); attributes=$($entry.Attributes); link=$($entry.LinkType); length=$($entry.Length)"
            if (-not $entry.PSIsContainer) {
                try { Write-Host "  SHA256: $((Get-FileHash -LiteralPath $entry.FullName -Algorithm SHA256).Hash)" }
                catch { Write-Warning "Hash unavailable: $($_.Exception.Message)" }
            }
        }
        if (Test-Path -LiteralPath $Fixture.Target -PathType Leaf) {
            try {
                $streams = @(Get-Item -LiteralPath $Fixture.Target -Stream *)
                Write-Host ('  Streams: ' + (($streams | ForEach-Object { "$($_.Stream):$($_.Length)" }) -join '; '))
            } catch { Write-Warning "Stream diagnosis unavailable: $($_.Exception.Message)" }
            try { Write-Host "  ACL SDDL: $((Get-Acl -LiteralPath $Fixture.Target).Sddl)" }
            catch { Write-Warning "ACL diagnosis unavailable: $($_.Exception.Message)" }
        }
    } catch { Write-Warning "Fixture inventory unavailable: $($_.Exception.Message)" }
}

function Test-SevenZipOverwriteHost {
    param([Parameter(Mandatory)]$Fixture)
    Write-SevenZipOverwriteEvidence -Fixture $Fixture -Phase Before
    try {
        Assert-True ((Read-PanelPath) -ceq $source) '7z overwrite source panel'
        Send-Keys '{TAB}'
        Assert-True ((Read-PanelPath) -ceq $destination) '7z overwrite destination panel'
        Send-Keys '{TAB}'
        Assert-True ((Read-PanelPath) -ceq $source) '7z overwrite source panel active'
        Send-Keys '{END}'
        Assert-True ((Read-FocusedFullname) -ceq $Fixture.Archive) 'Exact archive selected, not disk file'
        Send-Keys '{ENTER}'
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited opening overwrite fixture.' }
            if (Get-TestDialog) { throw "Unexpected archive open dialog: $(Get-TestDialog)" }
            (Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive
        } '7z overwrite archive panel'
        $process.Refresh()
        Assert-True (@($process.Modules | Where-Object {
            [string]::Equals($_.FileName, $Fixture.Plugin, [StringComparison]::OrdinalIgnoreCase)
        }).Count -eq 1) 'Exact built 7-Zip SPL loaded'
        Send-Keys '{END}'
        Assert-True ((Read-FocusedFilename) -ceq $Fixture.Leaf) 'Exact Unicode collision member'
        Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Exact archive panel before F5'
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Target -Algorithm SHA256).Hash -ceq $Fixture.OldHash) 'Original destination before F5'
        [SalamanderGuiNative]::PostVerifiedLargeCopyCommand($mainWindowHandle, [uint32]$process.Id)
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited before overwrite copy confirmation.' }
            [ZipHostDialogs]::TryConfirm($mainWindowHandle, [uint32]$process.Id, $false, $destination, '', $Fixture.Leaf)
        } 'verified archive F5 copy dialog'
        $decision = $SevenZipHostCase.Substring('Overwrite'.Length)
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited before overwrite decision.' }
            $errorText = [ZipHostDialogs]::ArchiveCopyError($mainWindowHandle, [uint32]$process.Id)
            if ($errorText) { throw "Archive copy error before $decision : $errorText" }
            [ZipHostDialogs]::TryArchiveOverwrite($mainWindowHandle, [uint32]$process.Id, $Fixture.Target, $Fixture.Leaf, $decision)
        } "verified overwrite dialog and $decision decision"
        Write-Host "Selected verified legacy overwrite decision: $decision"
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited after overwrite decision.' }
            $errorText = [ZipHostDialogs]::ArchiveCopyError($mainWindowHandle, [uint32]$process.Id)
            if ($errorText) { throw "Archive copy error after $decision : $errorText" }
            [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle) -and -not (Get-TestDialog)
        } "7z overwrite operation finished after $decision" -TimeoutSecondsOverride 60
        Wait-ForGuiResponsive
        $expected = if ($decision -ceq 'Yes') { $Fixture.NewHash } else { $Fixture.OldHash }
        $entries = @(Get-ChildItem -LiteralPath $destination -Force)
        Assert-True ($entries.Count -eq 1 -and $entries[0].Name -ceq $Fixture.Leaf -and -not $entries[0].PSIsContainer) 'Exact target inventory; no staging or recovery residue'
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Target -Algorithm SHA256).Hash -ceq $expected) "Destination bytes after $decision"
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Archive -Algorithm SHA256).Hash -ceq $Fixture.ArchiveHash) 'Archive unchanged'
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Incoming -Algorithm SHA256).Hash -ceq $Fixture.NewHash) 'Independent incoming bytes unchanged'
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Guard -Algorithm SHA256).Hash -ceq $Fixture.GuardHash) 'Independent guard unchanged'
        Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Archive remains open'
        Write-Host "PASS: real 7-Zip Unicode F5 collision $decision."
    }
    finally { Write-SevenZipOverwriteEvidence -Fixture $Fixture -Phase After }
}

# Independent RED case for multiple colliding files within one selected
# Unicode archive directory. Existing single-file/merge cases are unchanged.
function Initialize-SevenZipDirectoryOverwriteFixture {
    if ($root -match '[^\x20-\x7e]' -or $root.Length -ge 200) { throw '7z batch overwrite requires a short ASCII temporary root.' }
    $module = Join-Path (Split-Path -Parent $SalamanderExe) 'plugins\7zip\7zip.spl'
    if (-not (Test-Path -LiteralPath $module -PathType Leaf)) { throw "Missing built 7-Zip plugin: $module" }
    if (-not (Test-Path -LiteralPath $ZipHostSevenZip -PathType Leaf)) { throw 'Missing independent 7-Zip fixture tool.' }
    $unicode = [string][char]0x4E2D + [string][char]0x6587 + [char]::ConvertFromUtf32(0x1F680)
    $directory = 'a-batch-' + $unicode
    $seed = [IO.Directory]::CreateDirectory((Join-Path $root '7z-batch-input')).FullName
    $reference = [IO.Directory]::CreateDirectory((Join-Path $root '7z-batch-reference')).FullName
    $null = [IO.Directory]::CreateDirectory((Join-Path $seed $directory))
    $null = [IO.Directory]::CreateDirectory((Join-Path $destination $directory))
    $members = @()
    foreach ($index in 1..3) {
        $leaf = "file-$index-" + $unicode + '.txt'
        $relative = $directory + '\' + $leaf
        $incoming = Join-Path $seed $relative
        $target = Join-Path $destination $relative
        [IO.File]::WriteAllText($incoming, "Independent incoming member $index", [Text.Encoding]::ASCII)
        $oldHash = $null
        if ($index -le 2) {
            [IO.File]::WriteAllText($target, "Original existing member $index, must not be silently changed", [Text.Encoding]::ASCII)
            $oldHash = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
        }
        $newHash = (Get-FileHash -LiteralPath $incoming -Algorithm SHA256).Hash
        Assert-True ($newHash -cne $oldHash) "Distinct original and incoming member $index"
        $members += [pscustomobject]@{ Relative = $relative; Target = $target; Incoming = $incoming; OldHash = $oldHash; NewHash = $newHash }
    }
    $guardRelative = $directory + '\preexisting-guard.txt'
    $guard = Join-Path $destination $guardRelative
    [IO.File]::WriteAllText($guard, 'Independent existing target guard', [Text.Encoding]::ASCII)
    $control = Join-Path $seed 'keep.txt'
    [IO.File]::WriteAllText($control, 'Unselected root control', [Text.Encoding]::ASCII)
    $archive = Join-Path $source 'fixture.7z'
    $null = Invoke-ZipHostFixtureTool -Arguments @('a','-t7z','-m0=LZMA2','-bd','-y',$archive,'keep.txt',$directory) -Directory $seed
    $null = Invoke-ZipHostFixtureTool -Arguments @('t','-bd',$archive) -Directory $seed
    $null = Invoke-ZipHostFixtureTool -Arguments @('x','-bd','-y',"-o$reference",$archive) -Directory $seed
    $expected = @('keep.txt', $directory) + @($members | ForEach-Object { $_.Relative })
    $actual = @([IO.Directory]::EnumerateFileSystemEntries($reference, '*', [IO.SearchOption]::AllDirectories) |
        ForEach-Object { [IO.Path]::GetRelativePath($reference, $_) })
    Assert-True ((($actual | Sort-Object -CaseSensitive) -join [char]0) -ceq
        (($expected | Sort-Object -CaseSensitive) -join [char]0)) 'Exact independent batch archive inventory'
    foreach ($member in $members) {
        Assert-True ((Get-FileHash -LiteralPath (Join-Path $reference $member.Relative) -Algorithm SHA256).Hash -ceq $member.NewHash) "Independent batch reference bytes: $($member.Relative)"
    }
    $controlHash = (Get-FileHash -LiteralPath $control -Algorithm SHA256).Hash
    Assert-True ((Get-FileHash -LiteralPath (Join-Path $reference 'keep.txt') -Algorithm SHA256).Hash -ceq $controlHash) 'Independent root control bytes'
    [pscustomobject]@{
        Archive = $archive; ArchiveHash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash
        Plugin = [IO.Path]::GetFullPath($module); Directory = $directory; Members = $members
        Guard = $guard; GuardRelative = $guardRelative; GuardHash = (Get-FileHash -LiteralPath $guard -Algorithm SHA256).Hash
        Control = $control; ControlHash = $controlHash
    }
}

function Test-SevenZipDirectoryOverwriteHost {
    param([Parameter(Mandatory)]$Fixture)
    Assert-True ((Read-PanelPath) -ceq $source) '7z batch source panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $destination) '7z batch target panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $source) '7z batch active source panel'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFullname) -ceq $Fixture.Archive) 'Exact batch archive selected'
    Send-Keys '{ENTER}'
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited opening batch archive.' }
        if (Get-TestDialog) { throw "Unexpected batch archive dialog: $(Get-TestDialog)" }
        (Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive
    } '7z batch archive open'
    $process.Refresh()
    Assert-True (@($process.Modules | Where-Object {
        [string]::Equals($_.FileName, $Fixture.Plugin, [StringComparison]::OrdinalIgnoreCase)
    }).Count -eq 1) 'Exact built 7-Zip SPL loaded for batch'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq 'keep.txt') 'Unselected batch root control visible'
    Send-Keys '{UP}'
    Assert-True ((Read-FocusedFilename) -ceq $Fixture.Directory) 'Exact Unicode batch directory selected'
    Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Exact batch archive panel before F5'
    $collisions = @($Fixture.Members | Where-Object { $_.OldHash })
    Assert-True ($collisions.Count -eq 2) 'Exactly two colliding batch files'
    $before = @([IO.Directory]::EnumerateFileSystemEntries($destination, '*', [IO.SearchOption]::AllDirectories) |
        ForEach-Object { [IO.Path]::GetRelativePath($destination, $_) })
    $expectedBefore = @($Fixture.Directory, $Fixture.GuardRelative) + @($collisions | ForEach-Object { $_.Relative })
    Assert-True ((($before | Sort-Object -CaseSensitive) -join [char]0) -ceq
        (($expectedBefore | Sort-Object -CaseSensitive) -join [char]0)) 'Exact batch target inventory before F5'
    foreach ($member in $collisions) {
        Assert-True ((Get-FileHash -LiteralPath $member.Target -Algorithm SHA256).Hash -ceq $member.OldHash) "Original batch member: $($member.Relative)"
    }
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Guard -Algorithm SHA256).Hash -ceq $Fixture.GuardHash) 'Batch guard before F5'
    $decided = [System.Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    try {
        [SalamanderGuiNative]::PostVerifiedLargeCopyCommand($mainWindowHandle, [uint32]$process.Id)
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited before batch copy confirmation.' }
            [ZipHostDialogs]::TryConfirm($mainWindowHandle, [uint32]$process.Id, $false, $destination, '', $Fixture.Directory)
        } 'verified native 7z batch directory copy dialog'
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited before batch overwrite decisions.' }
            $errorText = [ZipHostDialogs]::ArchiveCopyError($mainWindowHandle, [uint32]$process.Id)
            if ($errorText) { throw "Archive copy error before batch overwrite completion: $errorText" }
            foreach ($member in $collisions) {
                if ($decided.Contains($member.Relative)) { continue }
                if ([ZipHostDialogs]::TryArchiveOverwrite($mainWindowHandle, [uint32]$process.Id, $member.Target, $member.Relative, 'Yes')) {
                    [void]$decided.Add($member.Relative)
                    Write-Host "Selected verified legacy Yes for: $($member.Relative)"
                    break
                }
            }
            $decided.Count -eq 2
        } 'two individually verified overwrite decisions' -TimeoutSecondsOverride 60
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited after batch overwrite decisions.' }
            $errorText = [ZipHostDialogs]::ArchiveCopyError($mainWindowHandle, [uint32]$process.Id)
            if ($errorText) { throw "Archive copy error after batch overwrite: $errorText" }
            [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle) -and -not (Get-TestDialog)
        } '7z batch overwrite finished' -TimeoutSecondsOverride 60
        Wait-ForGuiResponsive
        $actual = @([IO.Directory]::EnumerateFileSystemEntries($destination, '*', [IO.SearchOption]::AllDirectories) |
            ForEach-Object { [IO.Path]::GetRelativePath($destination, $_) })
        $expected = @($Fixture.Directory, $Fixture.GuardRelative) + @($Fixture.Members | ForEach-Object { $_.Relative })
        Assert-True ((($actual | Sort-Object -CaseSensitive) -join [char]0) -ceq
            (($expected | Sort-Object -CaseSensitive) -join [char]0)) 'Exact batch target inventory without staging residue'
        foreach ($member in $Fixture.Members) {
            Assert-True ((Get-FileHash -LiteralPath $member.Target -Algorithm SHA256).Hash -ceq $member.NewHash) "Exact extracted batch member: $($member.Relative)"
            Assert-True ((Get-FileHash -LiteralPath $member.Incoming -Algorithm SHA256).Hash -ceq $member.NewHash) "Independent batch seed unchanged: $($member.Relative)"
        }
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Guard -Algorithm SHA256).Hash -ceq $Fixture.GuardHash) 'Batch target guard unchanged'
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Control -Algorithm SHA256).Hash -ceq $Fixture.ControlHash) 'Unselected root control unchanged'
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Archive -Algorithm SHA256).Hash -ceq $Fixture.ArchiveHash) 'Batch archive unchanged'
        Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Archive remains open after batch overwrite'
        Write-Host 'PASS: real 7-Zip F5 batch overwrite with two verified Yes decisions and three exact output hashes.'
    }
    finally {
        Write-Host "7z batch overwrite decisions completed: $($decided.Count)/2"
        try {
            foreach ($member in $Fixture.Members) {
                if (Test-Path -LiteralPath $member.Target -PathType Leaf) {
                    Write-Host "Batch target $($member.Relative): $((Get-FileHash -LiteralPath $member.Target -Algorithm SHA256).Hash); old=$($member.OldHash); incoming=$($member.NewHash)"
                } else { Write-Host "Batch target absent: $($member.Relative)" }
            }
            Write-Host "Batch guard SHA256: $((Get-FileHash -LiteralPath $Fixture.Guard -Algorithm SHA256).Hash); expected=$($Fixture.GuardHash)"
        } catch { Write-Warning "Batch evidence unavailable: $($_.Exception.Message)" }
    }
}

# Additional policy scenarios use the same independent fixture; the existing
# two-Yes regression is deliberately left intact.
function Test-SevenZipDirectoryOverwritePolicyHost {
    param([Parameter(Mandatory)]$Fixture,
          [Parameter(Mandatory)][ValidateSet('Skip','Cancel','All','SkipAll')][string]$Policy)
    $decisionCount = if ($Policy -in @('Skip','Cancel')) { 2 } else { 1 }
    Assert-True ((Read-PanelPath) -ceq $source) '7z batch source panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $destination) '7z batch target panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $source) '7z batch active source panel'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFullname) -ceq $Fixture.Archive) 'Exact batch archive selected'
    Send-Keys '{ENTER}'
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited opening batch archive.' }
        if (Get-TestDialog) { throw "Unexpected batch archive dialog: $(Get-TestDialog)" }
        (Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive
    } '7z batch archive open'
    $process.Refresh()
    Assert-True (@($process.Modules | Where-Object {
        [string]::Equals($_.FileName, $Fixture.Plugin, [StringComparison]::OrdinalIgnoreCase)
    }).Count -eq 1) 'Exact built 7-Zip SPL loaded for batch'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq 'keep.txt') 'Unselected batch root control visible'
    Send-Keys '{UP}'
    Assert-True ((Read-FocusedFilename) -ceq $Fixture.Directory) 'Exact Unicode batch directory selected'
    Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Exact batch archive panel before F5'
    $collisions = @($Fixture.Members | Where-Object { $_.OldHash })
    Assert-True ($collisions.Count -eq 2) 'Exactly two colliding batch files'
    $before = @([IO.Directory]::EnumerateFileSystemEntries($destination, '*', [IO.SearchOption]::AllDirectories) |
        ForEach-Object { [IO.Path]::GetRelativePath($destination, $_) })
    $expectedBefore = @($Fixture.Directory, $Fixture.GuardRelative) + @($collisions | ForEach-Object { $_.Relative })
    Assert-True ((($before | Sort-Object -CaseSensitive) -join [char]0) -ceq
        (($expectedBefore | Sort-Object -CaseSensitive) -join [char]0)) 'Exact batch target inventory before F5'
    foreach ($member in $collisions) {
        Assert-True ((Get-FileHash -LiteralPath $member.Target -Algorithm SHA256).Hash -ceq $member.OldHash) "Original batch member: $($member.Relative)"
    }
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Guard -Algorithm SHA256).Hash -ceq $Fixture.GuardHash) 'Batch guard before F5'
    $decided = [System.Collections.Generic.Dictionary[string,string]]::new([StringComparer]::Ordinal)
    try {
        [SalamanderGuiNative]::PostVerifiedLargeCopyCommand($mainWindowHandle, [uint32]$process.Id)
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited before batch copy confirmation.' }
            [ZipHostDialogs]::TryConfirm($mainWindowHandle, [uint32]$process.Id, $false, $destination, '', $Fixture.Directory)
        } 'verified native 7z batch directory copy dialog'
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited before batch overwrite decisions.' }
            $errorText = [ZipHostDialogs]::ArchiveCopyError($mainWindowHandle, [uint32]$process.Id)
            if ($errorText) { throw "Archive copy error before batch overwrite completion: $errorText" }
            $decision = switch ($Policy) {
                'Skip' { if ($decided.Count -eq 0) { 'Skip' } else { 'Yes' } }
                'Cancel' { if ($decided.Count -eq 0) { 'Yes' } else { 'Cancel' } }
                'All' { 'All' }
                'SkipAll' { 'Skip All' }
            }
            foreach ($member in $collisions) {
                if ($decided.ContainsKey($member.Relative)) { continue }
                $clicked = if ($Policy -in @('All','SkipAll')) {
                    [ZipHostDialogs]::TryArchiveOverwriteBatchPolicy($mainWindowHandle, [uint32]$process.Id, $member.Target, $member.Relative, $decision)
                } else {
                    [ZipHostDialogs]::TryArchiveOverwrite($mainWindowHandle, [uint32]$process.Id, $member.Target, $member.Relative, $decision)
                }
                if ($clicked) {
                    $decided.Add($member.Relative, $decision)
                    Write-Host "Selected verified legacy $decision for: $($member.Relative)"
                    break
                }
            }
            $decided.Count -eq $decisionCount
        } "verified overwrite decisions for $Policy" -TimeoutSecondsOverride 60
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited after batch overwrite decisions.' }
            $errorText = [ZipHostDialogs]::ArchiveCopyError($mainWindowHandle, [uint32]$process.Id)
            if ($errorText) { throw "Archive copy error after batch overwrite: $errorText" }
            [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle) -and -not (Get-TestDialog)
        } '7z batch overwrite finished' -TimeoutSecondsOverride 60
        Wait-ForGuiResponsive
        $actual = @([IO.Directory]::EnumerateFileSystemEntries($destination, '*', [IO.SearchOption]::AllDirectories) |
            ForEach-Object { [IO.Path]::GetRelativePath($destination, $_) })
        $expected = if ($Policy -eq 'Cancel') { $expectedBefore } else {
            @($Fixture.Directory, $Fixture.GuardRelative) + @($Fixture.Members | ForEach-Object { $_.Relative })
        }
        Assert-True ((($actual | Sort-Object -CaseSensitive) -join [char]0) -ceq
            (($expected | Sort-Object -CaseSensitive) -join [char]0)) 'Exact batch target inventory without staging residue'
        foreach ($member in $Fixture.Members) {
            $expectedHash = $member.NewHash
            if ($Policy -eq 'Cancel' -or ($Policy -eq 'SkipAll' -and $member.OldHash) -or
                ($Policy -eq 'Skip' -and $decided.ContainsKey($member.Relative) -and $decided[$member.Relative] -ceq 'Skip')) {
                $expectedHash = $member.OldHash
            }
            if ($expectedHash) {
                Assert-True ((Get-FileHash -LiteralPath $member.Target -Algorithm SHA256).Hash -ceq $expectedHash) "Exact $Policy batch target: $($member.Relative)"
            } else {
                Assert-True (-not (Test-Path -LiteralPath $member.Target)) "Cancelled new member absent: $($member.Relative)"
            }
            Assert-True ((Get-FileHash -LiteralPath $member.Incoming -Algorithm SHA256).Hash -ceq $member.NewHash) "Independent batch seed unchanged: $($member.Relative)"
        }
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Guard -Algorithm SHA256).Hash -ceq $Fixture.GuardHash) 'Batch target guard unchanged'
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Control -Algorithm SHA256).Hash -ceq $Fixture.ControlHash) 'Unselected root control unchanged'
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Archive -Algorithm SHA256).Hash -ceq $Fixture.ArchiveHash) 'Batch archive unchanged'
        Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Archive remains open after batch overwrite'
        Assert-True ($decided.Count -eq $decisionCount) "Exact $Policy dialog decision count"
        Write-Host "PASS: real 7-Zip F5 batch $Policy with exact decision count, target inventory and SHA-256 integrity."
    }
    finally {
        Write-Host "7z batch overwrite decisions completed: $($decided.Count)/$decisionCount"
        try {
            foreach ($member in $Fixture.Members) {
                if (Test-Path -LiteralPath $member.Target -PathType Leaf) {
                    Write-Host "Batch target $($member.Relative): $((Get-FileHash -LiteralPath $member.Target -Algorithm SHA256).Hash); old=$($member.OldHash); incoming=$($member.NewHash)"
                } else { Write-Host "Batch target absent: $($member.Relative)" }
            }
            Write-Host "Batch guard SHA256: $((Get-FileHash -LiteralPath $Fixture.Guard -Algorithm SHA256).Hash); expected=$($Fixture.GuardHash)"
        } catch { Write-Warning "Batch evidence unavailable: $($_.Exception.Message)" }
    }
}

# Negative integration cases: a later unsafe collision must not publish
# an earlier approved member. These characterize safe refusal, not full
# support for special targets or failure during publication.
function Test-SevenZipDirectoryOverwriteRefusalHost {
    param([Parameter(Mandatory)]$Fixture,
          [Parameter(Mandatory)][ValidateSet('LockedTarget','AdsTarget')][string]$Scenario)
    Assert-True ((Read-PanelPath) -ceq $source) '7z batch source panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $destination) '7z batch target panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $source) '7z batch active source panel'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFullname) -ceq $Fixture.Archive) 'Exact batch archive selected'
    Send-Keys '{ENTER}'
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited opening batch archive.' }
        if (Get-TestDialog) { throw "Unexpected batch archive dialog: $(Get-TestDialog)" }
        (Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive
    } '7z batch archive open'
    $process.Refresh()
    Assert-True (@($process.Modules | Where-Object {
        [string]::Equals($_.FileName, $Fixture.Plugin, [StringComparison]::OrdinalIgnoreCase)
    }).Count -eq 1) 'Exact built 7-Zip SPL loaded for batch'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq 'keep.txt') 'Unselected batch root control visible'
    Send-Keys '{UP}'
    Assert-True ((Read-FocusedFilename) -ceq $Fixture.Directory) 'Exact Unicode batch directory selected'
    Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Exact batch archive panel before F5'
    $collisions = @($Fixture.Members | Where-Object { $_.OldHash })
    Assert-True ($collisions.Count -eq 2) 'Exactly two colliding batch files'
    $before = @([IO.Directory]::EnumerateFileSystemEntries($destination, '*', [IO.SearchOption]::AllDirectories) |
        ForEach-Object { [IO.Path]::GetRelativePath($destination, $_) })
    $expectedBefore = @($Fixture.Directory, $Fixture.GuardRelative) + @($collisions | ForEach-Object { $_.Relative })
    Assert-True ((($before | Sort-Object -CaseSensitive) -join [char]0) -ceq
        (($expectedBefore | Sort-Object -CaseSensitive) -join [char]0)) 'Exact batch target inventory before F5'
    foreach ($member in $collisions) {
        Assert-True ((Get-FileHash -LiteralPath $member.Target -Algorithm SHA256).Hash -ceq $member.OldHash) "Original batch member: $($member.Relative)"
    }
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Guard -Algorithm SHA256).Hash -ceq $Fixture.GuardHash) 'Batch guard before F5'
    $first = $collisions[0]
    $second = $collisions[1]
    Assert-True ($first.Relative -clike '*\file-1-*' -and $second.Relative -clike '*\file-2-*') 'Exact independent refusal fixture order'
    $lock = $null
    $decided = [System.Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    $evidence = [pscustomobject]@{ ErrorText = $null }
    $streamName = 'OpenSalRefusalGuard'
    $streamText = 'Independent named stream must survive refused replacement.'
    $expectedDecisions = if ($Scenario -eq 'LockedTarget') { 1 } else { 2 }
    $expectedCode = if ($Scenario -eq 'LockedTarget') { '0x00000020' } else { '0x00000032' }
    $expectedDetail = if ($Scenario -eq 'LockedTarget') { 'Overwrite: open existing target' } else { 'Overwrite: target contains named data streams' }
    try {
        if ($Scenario -eq 'LockedTarget') {
            # FILE_SHARE_READ allows independent content verification but
            # denies the host's required DELETE access on the second file.
            $lock = [IO.File]::Open($second.Target, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::Read)
            Assert-True ($lock.CanRead) 'Second collision is held without write/delete sharing'
        } else {
            Set-Content -LiteralPath $second.Target -Stream $streamName -Value $streamText -Encoding ascii -NoNewline -ErrorAction Stop
            Assert-True ((Get-Content -LiteralPath $second.Target -Stream $streamName -Raw -ErrorAction Stop) -ceq $streamText) 'Independent named stream exists before F5'
            Assert-True ((Get-FileHash -LiteralPath $second.Target -Algorithm SHA256).Hash -ceq $second.OldHash) 'Named stream setup leaves original default stream unchanged'
        }
        [SalamanderGuiNative]::PostVerifiedLargeCopyCommand($mainWindowHandle, [uint32]$process.Id)
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited before refusal copy confirmation.' }
            [ZipHostDialogs]::TryConfirm($mainWindowHandle, [uint32]$process.Id, $false, $destination, '', $Fixture.Directory)
        } 'verified native 7z refusal directory copy dialog'
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited before expected refusal.' }
            $errorText = [ZipHostDialogs]::ArchiveCopyError($mainWindowHandle, [uint32]$process.Id)
            if ($errorText) {
                $evidence.ErrorText = $errorText
                return $true
            }
            if ($decided.Count -lt $expectedDecisions) {
                $member = $collisions[$decided.Count]
                if ([ZipHostDialogs]::TryArchiveOverwrite($mainWindowHandle, [uint32]$process.Id, $member.Target, $member.Relative, 'Yes')) {
                    [void]$decided.Add($member.Relative)
                    Write-Host "Selected verified legacy Yes before $Scenario refusal: $($member.Relative)"
                }
            }
            return $false
        } "verified $Scenario refusal dialog" -TimeoutSecondsOverride 60
        Write-Host "Verified archive refusal: $($evidence.ErrorText)"
        Assert-True ($decided.Count -eq $expectedDecisions -and $decided.Contains($first.Relative)) 'Exact prior overwrite decision count'
        Assert-True ($evidence.ErrorText.Contains($expectedCode, [StringComparison]::OrdinalIgnoreCase) -and
            $evidence.ErrorText.Contains($expectedDetail, [StringComparison]::Ordinal)) "Exact $Scenario error code and failing operation"
        # The host reports this error only after the staging batch has closed.
        # Leave this verified error dialog untouched; the enclosing driver
        # terminates its isolated test process without persisting user config.
        $actual = @([IO.Directory]::EnumerateFileSystemEntries($destination, '*', [IO.SearchOption]::AllDirectories) |
            ForEach-Object { [IO.Path]::GetRelativePath($destination, $_) })
        Assert-True ((($actual | Sort-Object -CaseSensitive) -join [char]0) -ceq
            (($expectedBefore | Sort-Object -CaseSensitive) -join [char]0)) 'Exact refused target inventory without staging/recovery residue'
        foreach ($member in $Fixture.Members) {
            if ($member.OldHash) {
                Assert-True ((Get-FileHash -LiteralPath $member.Target -Algorithm SHA256).Hash -ceq $member.OldHash) "Refusal preserves original bytes: $($member.Relative)"
            } else {
                Assert-True (-not (Test-Path -LiteralPath $member.Target)) "Refusal publishes no new member: $($member.Relative)"
            }
            Assert-True ((Get-FileHash -LiteralPath $member.Incoming -Algorithm SHA256).Hash -ceq $member.NewHash) "Independent seed unchanged: $($member.Relative)"
        }
        if ($Scenario -eq 'AdsTarget') {
            Assert-True ((Get-Content -LiteralPath $second.Target -Stream $streamName -Raw -ErrorAction Stop) -ceq $streamText) 'Original named stream remains byte-identical'
            $streams = @(Get-Item -LiteralPath $second.Target -Stream * -ErrorAction Stop)
            Assert-True ($streams.Count -eq 2 -and @($streams | Where-Object { $_.Stream -ceq $streamName }).Count -eq 1) 'Exact default and named stream inventory'
        }
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Guard -Algorithm SHA256).Hash -ceq $Fixture.GuardHash) 'Refusal guard unchanged'
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Control -Algorithm SHA256).Hash -ceq $Fixture.ControlHash) 'Refusal unselected root control unchanged'
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Archive -Algorithm SHA256).Hash -ceq $Fixture.ArchiveHash) 'Refusal source archive unchanged'
        Assert-True (-not $process.HasExited) 'Host still alive at expected refusal'
        Write-Host "PASS: real 7-Zip F5 $Scenario refusal preserves all original members and publishes nothing."
    }
    finally {
        if ($null -ne $lock) { $lock.Dispose() }
        Write-Host "7z refusal decisions completed: $($decided.Count)/$expectedDecisions; expected $expectedCode; observed $($evidence.ErrorText)"
    }
}

# Regression for a predictable later security mismatch, before any publication.
function Test-SevenZipDirectoryOverwriteAclPreflightHost {
    param([Parameter(Mandatory)]$Fixture)
    Assert-True ((Read-PanelPath) -ceq $source) '7z batch source panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $destination) '7z batch target panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $source) '7z batch active source panel'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFullname) -ceq $Fixture.Archive) 'Exact batch archive selected'
    Send-Keys '{ENTER}'
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited opening batch archive.' }
        if (Get-TestDialog) { throw "Unexpected batch archive dialog: $(Get-TestDialog)" }
        (Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive
    } '7z batch archive open'
    $process.Refresh()
    Assert-True (@($process.Modules | Where-Object {
        [string]::Equals($_.FileName, $Fixture.Plugin, [StringComparison]::OrdinalIgnoreCase)
    }).Count -eq 1) 'Exact built 7-Zip SPL loaded for batch'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq 'keep.txt') 'Unselected batch root control visible'
    Send-Keys '{UP}'
    Assert-True ((Read-FocusedFilename) -ceq $Fixture.Directory) 'Exact Unicode batch directory selected'
    Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Exact batch archive panel before F5'
    $collisions = @($Fixture.Members | Where-Object { $_.OldHash })
    Assert-True ($collisions.Count -eq 2) 'Exactly two colliding batch files'
    $before = @([IO.Directory]::EnumerateFileSystemEntries($destination, '*', [IO.SearchOption]::AllDirectories) |
        ForEach-Object { [IO.Path]::GetRelativePath($destination, $_) })
    $expectedBefore = @($Fixture.Directory, $Fixture.GuardRelative) + @($collisions | ForEach-Object { $_.Relative })
    Assert-True ((($before | Sort-Object -CaseSensitive) -join [char]0) -ceq
        (($expectedBefore | Sort-Object -CaseSensitive) -join [char]0)) 'Exact batch target inventory before F5'
    foreach ($member in $collisions) {
        Assert-True ((Get-FileHash -LiteralPath $member.Target -Algorithm SHA256).Hash -ceq $member.OldHash) "Original batch member: $($member.Relative)"
    }
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Guard -Algorithm SHA256).Hash -ceq $Fixture.GuardHash) 'Batch guard before F5'
    $first = $collisions[0]
    $second = $collisions[1]
    Assert-True ($first.Relative -clike '*\file-1-*' -and $second.Relative -clike '*\file-2-*') 'Exact independent refusal fixture order'
    # Protect the existing DACL and convert inherited ACEs to explicit ACEs.
    # Preserve permissions while making its descriptor different from newly
    # staged siblings. This is a deterministic preflight error, not a race.
    $originalFirstAcl = (Get-Acl -LiteralPath $first.Target -ErrorAction Stop).Sddl
    $guardAcl = (Get-Acl -LiteralPath $Fixture.Guard -ErrorAction Stop).Sddl
    $acl = Get-Acl -LiteralPath $second.Target -ErrorAction Stop
    Assert-True ($originalFirstAcl -ceq $guardAcl -and $acl.Sddl -ceq $guardAcl -and -not $acl.AreAccessRulesProtected) 'Both original targets start with the ordinary inherited ACL'
    $acl.SetAccessRuleProtection($true, $true)
    Set-Acl -LiteralPath $second.Target -AclObject $acl -ErrorAction Stop
    $changedAcl = Get-Acl -LiteralPath $second.Target -ErrorAction Stop
    $originalSecondAcl = $changedAcl.Sddl
    Assert-True ($changedAcl.AreAccessRulesProtected -and $originalSecondAcl -cne $guardAcl) 'Second target has a distinct protected DACL before F5'
    Assert-True ((Get-FileHash -LiteralPath $second.Target -Algorithm SHA256).Hash -ceq $second.OldHash) 'ACL setup preserves original file bytes'
    $decided = [System.Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    $evidence = [pscustomobject]@{ ErrorText = $null }
    [SalamanderGuiNative]::PostVerifiedLargeCopyCommand($mainWindowHandle, [uint32]$process.Id)
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited before ACL preflight copy confirmation.' }
        [ZipHostDialogs]::TryConfirm($mainWindowHandle, [uint32]$process.Id, $false, $destination, '', $Fixture.Directory)
    } 'verified native 7z ACL preflight copy dialog'
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited before expected ACL preflight refusal.' }
        $errorText = [ZipHostDialogs]::ArchiveCopyError($mainWindowHandle, [uint32]$process.Id)
        if ($errorText) {
            $evidence.ErrorText = $errorText
            return $true
        }
        if ($decided.Count -lt 2) {
            $member = $collisions[$decided.Count]
            if ([ZipHostDialogs]::TryArchiveOverwrite($mainWindowHandle, [uint32]$process.Id, $member.Target, $member.Relative, 'Yes')) {
                [void]$decided.Add($member.Relative)
                Write-Host "Selected verified legacy Yes before ACL preflight: $($member.Relative)"
            }
        }
        return $false
    } 'verified ACL preflight refusal dialog' -TimeoutSecondsOverride 60
    Write-Host "Verified archive refusal: $($evidence.ErrorText)"
    Assert-True ($decided.Count -eq 2) 'Both overwrite decisions verified before ACL refusal'
    Assert-True ($evidence.ErrorText.Contains('0x00000032', [StringComparison]::OrdinalIgnoreCase) -and
        $evidence.ErrorText.Contains('Overwrite: original and staged security descriptor bytes differ', [StringComparison]::Ordinal)) 'Exact security descriptor mismatch diagnostic'
    # Capture all independent evidence before failing the first assertion.
    $actual = @([IO.Directory]::EnumerateFileSystemEntries($destination, '*', [IO.SearchOption]::AllDirectories) |
        ForEach-Object { [IO.Path]::GetRelativePath($destination, $_) })
    $firstHash = (Get-FileHash -LiteralPath $first.Target -Algorithm SHA256).Hash
    $secondHash = (Get-FileHash -LiteralPath $second.Target -Algorithm SHA256).Hash
    Write-Host "ACL preflight first target: actual=$firstHash; old=$($first.OldHash); incoming=$($first.NewHash)"
    Write-Host "ACL preflight second target: actual=$secondHash; old=$($second.OldHash); incoming=$($second.NewHash)"
    Write-Host "ACL preflight target inventory: $($actual -join '; ')"
    Assert-True ($firstHash -ceq $first.OldHash) 'Preflight ACL mismatch must not publish the earlier approved file'
    Assert-True ($secondHash -ceq $second.OldHash) 'Preflight ACL mismatch preserves the second original'
    Assert-True ((($actual | Sort-Object -CaseSensitive) -join [char]0) -ceq
        (($expectedBefore | Sort-Object -CaseSensitive) -join [char]0)) 'Exact refused target inventory without staging/recovery residue'
    Assert-True ((Get-Acl -LiteralPath $first.Target -ErrorAction Stop).Sddl -ceq $originalFirstAcl) 'First original security descriptor unchanged'
    Assert-True ((Get-Acl -LiteralPath $second.Target -ErrorAction Stop).Sddl -ceq $originalSecondAcl) 'Second protected security descriptor unchanged'
    foreach ($member in $Fixture.Members) {
        Assert-True ((Get-FileHash -LiteralPath $member.Incoming -Algorithm SHA256).Hash -ceq $member.NewHash) "Independent seed unchanged: $($member.Relative)"
    }
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Guard -Algorithm SHA256).Hash -ceq $Fixture.GuardHash) 'Refusal guard unchanged'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Control -Algorithm SHA256).Hash -ceq $Fixture.ControlHash) 'Refusal unselected root control unchanged'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Archive -Algorithm SHA256).Hash -ceq $Fixture.ArchiveHash) 'Refusal source archive unchanged'
    Assert-True (-not $process.HasExited) 'Host still alive at expected ACL refusal'
    Write-Host 'PASS: real 7-Zip F5 ACL mismatch is detected before any final file publication.'
}

# Independent identity reader for the simulated interrupted publication.
function Get-SevenZipRecoveryFixtureIdentity {
    param([Parameter(Mandatory)][string]$Path)
    if (-not ('OpenSalRecoveryFixtureIdentity' -as [type])) {
        Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Runtime.InteropServices;
using Microsoft.Win32.SafeHandles;
public static class OpenSalRecoveryFixtureIdentity {
    [StructLayout(LayoutKind.Sequential)]
    private struct Info {
        public uint Attributes, CreatedLow, CreatedHigh, AccessLow, AccessHigh,
            WriteLow, WriteHigh, Volume, SizeHigh, SizeLow, Links, IndexHigh, IndexLow;
    }
    [DllImport("kernel32.dll", SetLastError=true)]
    private static extern bool GetFileInformationByHandle(SafeFileHandle h, out Info i);
    public static string Read(string path) {
        using (var stream = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.Read)) {
            Info i;
            if (!GetFileInformationByHandle(stream.SafeFileHandle, out i))
                throw new System.ComponentModel.Win32Exception(Marshal.GetLastWin32Error());
            if ((i.Attributes & 0x410) != 0 || i.Links != 1 || (i.IndexHigh == 0 && i.IndexLow == 0))
                throw new InvalidOperationException("Fixture file is not an ordinary identifiable single-link file.");
            return FormattableString.Invariant($"{i.Volume}:{i.IndexHigh}:{i.IndexLow}");
        }
    }
}
'@
    }
    [OpenSalRecoveryFixtureIdentity]::Read($Path)
}

function Test-SevenZipDirectoryRecoveryRecordHost {
    param([Parameter(Mandatory)]$Fixture)
    $first = $Fixture.Members[0]
    $second = $Fixture.Members[1]
    $third = $Fixture.Members[2]
    Assert-True ($first.OldHash -and $second.OldHash -and -not $third.OldHash) 'Recovery fixture has two originals and one new member'
    $parent = Split-Path -Parent $first.Target
    $stage = Join-Path $parent '.opensal-7z-12345678-0000000000000001-0000000000000002.tmp'
    $backup = $stage + '.previous'
    $record = $stage + '.record'
    foreach ($artifact in @($stage,$backup,$record)) {
        Assert-True (-not (Test-Path -LiteralPath $artifact)) "Recovery artifact initially absent: $artifact"
    }
    # Reconstruct a real on-disk checkpoint, not a killed GUI host.
    [IO.File]::Copy($first.Incoming,$stage,$false)
    $oldIdentity = Get-SevenZipRecoveryFixtureIdentity -Path $first.Target
    $newIdentity = Get-SevenZipRecoveryFixtureIdentity -Path $stage
    Assert-True ($oldIdentity -cne $newIdentity) 'Distinct original and staging identities'
    [IO.File]::Move($first.Target,$backup)
    Assert-True ((Get-SevenZipRecoveryFixtureIdentity -Path $backup) -ceq $oldIdentity) 'Original identity retained at recovery name'
    Assert-True ((Get-FileHash -LiteralPath $backup -Algorithm SHA256).Hash -ceq $first.OldHash) 'Original bytes retained at recovery name'
    Assert-True ((Get-FileHash -LiteralPath $stage -Algorithm SHA256).Hash -ceq $first.NewHash) 'Staging bytes match independent incoming member'
    Assert-True ($first.Target -match '^[A-Za-z]:\\') 'Fixture uses an absolute local drive path'
    $targetW = '\\?\' + $first.Target
    $stageW = '\\?\' + $stage
    $backupW = '\\?\' + $backup
    $recordW = '\\?\' + $record
    $recordText = @(
        'Open Salamander archive recovery record v1'
        'Intent only; not a commit marker. Do not overwrite or delete by name alone.'
        "Target: $targetW"
        "Staging: $stageW"
        "Original recovery: $backupW"
        "Original identity (volume:index-high:index-low): $oldIdentity"
        "Staging identity (volume:index-high:index-low): $newIdentity"
    ) -join "`r`n"
    [IO.File]::WriteAllText($record, $recordText + "`r`n", [Text.UnicodeEncoding]::new($false,$true,$true))
    $recordHash = (Get-FileHash -LiteralPath $record -Algorithm SHA256).Hash
    $expectedInventory = @($Fixture.Directory,$Fixture.GuardRelative,$second.Relative) +
        @(@($stage,$backup,$record) | ForEach-Object { [IO.Path]::GetRelativePath($destination,$_) })
    $before = @([IO.Directory]::EnumerateFileSystemEntries($destination, '*', [IO.SearchOption]::AllDirectories) |
        ForEach-Object { [IO.Path]::GetRelativePath($destination, $_) })
    Assert-True ((($before | Sort-Object -CaseSensitive) -join [char]0) -ceq
        (($expectedInventory | Sort-Object -CaseSensitive) -join [char]0)) 'Exact independent interrupted-publication inventory before F5'
    Assert-True ((Get-FileHash -LiteralPath $second.Target -Algorithm SHA256).Hash -ceq $second.OldHash) 'Second original unchanged before F5'
    Assert-True ((Read-PanelPath) -ceq $source) '7z recovery source panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $destination) '7z recovery target panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $source) '7z recovery active source panel'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFullname) -ceq $Fixture.Archive) 'Exact recovery archive selected'
    Send-Keys '{ENTER}'
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited opening recovery archive.' }
        if (Get-TestDialog) { throw "Unexpected recovery archive dialog: $(Get-TestDialog)" }
        (Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive
    } '7z recovery archive open'
    $process.Refresh()
    Assert-True (@($process.Modules | Where-Object {
        [string]::Equals($_.FileName, $Fixture.Plugin, [StringComparison]::OrdinalIgnoreCase)
    }).Count -eq 1) 'Exact built 7-Zip SPL loaded for recovery'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq 'keep.txt') 'Unselected recovery root control visible'
    Send-Keys '{UP}'
    Assert-True ((Read-FocusedFilename) -ceq $Fixture.Directory) 'Exact Unicode recovery directory selected'
    Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Exact recovery archive panel before F5'
    $ownerId = [uint32]$process.Id
    [SalamanderGuiNative]::PostVerifiedLargeCopyCommand($mainWindowHandle, $ownerId)
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited before recovery copy confirmation.' }
        [ZipHostDialogs]::TryConfirm($mainWindowHandle, $ownerId, $false, $destination, '', $Fixture.Directory)
    } 'verified native 7z recovery directory copy dialog'
    $warning = "An earlier archive extraction left a recovery record.`n`n$recordW`n`nSelected destination:`n$targetW`n`nThe target is absent; the original and staging identities match their recovery names.`n`nNo recovery files were changed. Inspect the record and files before retrying."
    $evidence = [pscustomobject]@{ Warning = [IntPtr]::Zero; Terminal = [IntPtr]::Zero; Text = '' }
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited before recovery warning.' }
        $evidence.Warning = [SalamanderGuiNative]::FindVerifiedRecoveryPrompt($mainWindowHandle,$ownerId,$warning)
        if ($evidence.Warning -ne [IntPtr]::Zero) { return $true }
        return $false
    } 'exact owned recovery warning before any overwrite decision' -TimeoutSecondsOverride 60
    [SalamanderGuiNative]::ConfirmVerifiedRecoveryPrompt($mainWindowHandle,$ownerId,$evidence.Warning,$warning)
    Write-Host "PASS: exact recovery warning acknowledged: $recordW"
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited before terminal recovery refusal.' }
        if ([SalamanderGuiNative]::FindVerifiedRecoveryPrompt($mainWindowHandle,$ownerId,$warning) -ne [IntPtr]::Zero) { return $false }
        $observed = [ZipHostDialogs]::ArchiveCopyError($mainWindowHandle,$ownerId)
        if (-not $observed) { return $false }
        $prefix = 'Copy Error | '
        if (-not $observed.StartsWith($prefix,[StringComparison]::Ordinal)) { throw "Unexpected terminal recovery title: $observed" }
        $message = $observed.Substring($prefix.Length)
        # Acknowledgement was posted, not necessarily processed. The warning
        # can still exist with a disabled IDOK; do not mistake it for the
        # terminal refusal. Only the exact prior warning may be ignored.
        if ($message.Replace("`r`n","`n") -ceq $warning) { return $false }
        if (-not $message.Contains('0x00000050',[StringComparison]::OrdinalIgnoreCase) -or
            -not $message.TrimEnd().EndsWith('Archive: selected destination has an unresolved recovery record',[StringComparison]::Ordinal)) {
            throw "Unexpected terminal recovery refusal: $observed"
        }
        $evidence.Terminal = [SalamanderGuiNative]::FindVerifiedRecoveryPrompt($mainWindowHandle,$ownerId,$message)
        $evidence.Text = $message
        return $evidence.Terminal -ne [IntPtr]::Zero
    } 'verified terminal recovery refusal after staging cleanup' -TimeoutSecondsOverride 60
    Write-Host "PASS: exact terminal recovery refusal: $($evidence.Text)"
    [SalamanderGuiNative]::ConfirmVerifiedRecoveryPrompt($mainWindowHandle,$ownerId,$evidence.Terminal,$evidence.Text)
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited after recovery refusal.' }
        [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle) -and -not (Get-TestDialog)
    } '7z recovery refusal finished' -TimeoutSecondsOverride 60
    Wait-ForGuiResponsive
    $actual = @([IO.Directory]::EnumerateFileSystemEntries($destination, '*', [IO.SearchOption]::AllDirectories) |
        ForEach-Object { [IO.Path]::GetRelativePath($destination, $_) })
    Assert-True ((($actual | Sort-Object -CaseSensitive) -join [char]0) -ceq
        (($expectedInventory | Sort-Object -CaseSensitive) -join [char]0)) 'Exact recovery inventory unchanged after refusal'
    Assert-True (-not (Test-Path -LiteralPath $first.Target) -and -not (Test-Path -LiteralPath $third.Target)) 'Neither missing original target nor new member published'
    Assert-True ((Get-FileHash -LiteralPath $second.Target -Algorithm SHA256).Hash -ceq $second.OldHash) 'Second original bytes unchanged'
    Assert-True ((Get-FileHash -LiteralPath $backup -Algorithm SHA256).Hash -ceq $first.OldHash) 'Recovery original bytes unchanged'
    Assert-True ((Get-FileHash -LiteralPath $stage -Algorithm SHA256).Hash -ceq $first.NewHash) 'Recovery staging bytes unchanged'
    Assert-True ((Get-FileHash -LiteralPath $record -Algorithm SHA256).Hash -ceq $recordHash) 'Recovery record bytes unchanged'
    Assert-True ((Get-SevenZipRecoveryFixtureIdentity -Path $backup) -ceq $oldIdentity -and
        (Get-SevenZipRecoveryFixtureIdentity -Path $stage) -ceq $newIdentity) 'Recovery file identities unchanged'
    foreach ($member in $Fixture.Members) {
        Assert-True ((Get-FileHash -LiteralPath $member.Incoming -Algorithm SHA256).Hash -ceq $member.NewHash) "Independent seed unchanged: $($member.Relative)"
    }
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Guard -Algorithm SHA256).Hash -ceq $Fixture.GuardHash) 'Recovery guard unchanged'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Control -Algorithm SHA256).Hash -ceq $Fixture.ControlHash) 'Recovery unselected root control unchanged'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Archive -Algorithm SHA256).Hash -ceq $Fixture.ArchiveHash) 'Recovery source archive unchanged'
    Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Archive remains open after recovery refusal'
    Write-Host 'PASS: real 7-Zip F5 refuses an unresolved recovery record without publishing or modifying any recovery artifact.'
}

# Archived-record host coverage is independent of the unresolved-record fixture.
# Each case creates one private archive and one valid resolved checkpoint.
function Initialize-SevenZipResolvedRecoveryFixture {
    if ($root -match '[^\x20-\x7e]' -or $root.Length -ge 200) { throw 'Resolved recovery requires a short ASCII temporary root.' }
    $module = Join-Path (Split-Path -Parent $SalamanderExe) 'plugins\7zip\7zip.spl'
    Assert-True ([IO.File]::Exists($module)) 'Built 7-Zip plugin exists'
    Assert-True ([IO.File]::Exists($ZipHostSevenZip)) 'Independent 7-Zip tool exists'
    $unicode = [string][char]0x4E2D + [string][char]0x6587 + [char]::ConvertFromUtf32(0x1F680)
    $directory = 'a-resolved-' + $unicode
    $seed = [IO.Directory]::CreateDirectory((Join-Path $root '7z-resolved-input')).FullName
    $reference = [IO.Directory]::CreateDirectory((Join-Path $root '7z-resolved-reference')).FullName
    $seedParent = [IO.Directory]::CreateDirectory((Join-Path $seed $directory)).FullName
    $parent = [IO.Directory]::CreateDirectory((Join-Path $destination $directory)).FullName
    $stage = Join-Path $parent '.opensal-7z-12345678-0000000000000001-0000000000000002.tmp'
    $previous = $stage + '.previous'
    $active = $stage + '.record'
    $archived = $active + '.resolved'
    $original = Join-Path $parent ('original-' + $unicode + '.txt')
    $unrelated = Join-Path $parent ('unrelated-' + $unicode + '.txt')
    $guard = Join-Path $parent 'guard.txt'
    $new = Join-Path $parent 'z-new.txt'
    [IO.File]::WriteAllText($original,'Restored original bytes',[Text.Encoding]::ASCII)
    [IO.File]::WriteAllText($stage,'Retained staging bytes',[Text.Encoding]::ASCII)
    [IO.File]::WriteAllText($guard,'Independent guard bytes',[Text.Encoding]::ASCII)
    $originalIdentity = Get-SevenZipRecoveryFixtureIdentity -Path $original
    $stageIdentity = Get-SevenZipRecoveryFixtureIdentity -Path $stage
    $crlf = [string][char]13 + [char]10
    $recordText = @(
        'Open Salamander archive recovery record v1'
        'Intent only; not a commit marker. Do not overwrite or delete by name alone.'
        "Target: \\?\$original"
        "Staging: \\?\$stage"
        "Original recovery: \\?\$previous"
        "Original identity (volume:index-high:index-low): $originalIdentity"
        "Staging identity (volume:index-high:index-low): $stageIdentity"
    ) -join $crlf
    [IO.File]::WriteAllText($archived,$recordText + $crlf,[Text.UnicodeEncoding]::new($false,$true,$true))
    $target = switch ($SevenZipHostCase) {
        'ResolvedRecoveryStage' { $stage }
        'ResolvedRecoveryRecord' { $archived }
        'ResolvedRecoveryPrevious' { $previous }
        'ResolvedRecoveryActive' { $active }
        'ResolvedRecoveryOriginal' { $original }
        'ResolvedRecoveryUnrelated' { $unrelated }
        default { throw "Unknown resolved recovery scenario: $SevenZipHostCase" }
    }
    $blocked = $SevenZipHostCase -notin @('ResolvedRecoveryOriginal','ResolvedRecoveryUnrelated')
    $members = @(
        foreach ($path in @($target,$new)) {
            $leaf = [IO.Path]::GetFileName($path)
            $incoming = Join-Path $seedParent $leaf
            [IO.File]::WriteAllText($incoming,"Independent incoming $leaf",[Text.Encoding]::UTF8)
            $hash = (Get-FileHash -LiteralPath $incoming -Algorithm SHA256).Hash
            if ([IO.File]::Exists($path)) {
                Assert-True ($hash -cne (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash) "Distinct incoming and existing bytes: $leaf"
            }
            [pscustomobject]@{ Relative = $directory + '\' + $leaf; Target = $path; Incoming = $incoming; Hash = $hash }
        }
    )
    $control = Join-Path $seed 'keep.txt'
    [IO.File]::WriteAllText($control,'Unselected root control',[Text.Encoding]::ASCII)
    $archive = Join-Path $source 'fixture.7z'
    $null = Invoke-ZipHostFixtureTool -Arguments @('a','-t7z','-m0=LZMA2','-bd','-y',$archive,'keep.txt',$directory) -Directory $seed
    $null = Invoke-ZipHostFixtureTool -Arguments @('t','-bd',$archive) -Directory $seed
    $null = Invoke-ZipHostFixtureTool -Arguments @('x','-bd','-y',"-o$reference",$archive) -Directory $seed
    $referenceEntries = @([IO.Directory]::EnumerateFileSystemEntries($reference,'*',[IO.SearchOption]::AllDirectories) |
        ForEach-Object { [IO.Path]::GetRelativePath($reference,$_) })
    $expectedReference = @('keep.txt',$directory) + @($members | ForEach-Object { $_.Relative })
    Assert-True ((($referenceEntries | Sort-Object -CaseSensitive) -join [char]0) -ceq
        (($expectedReference | Sort-Object -CaseSensitive) -join [char]0)) 'Exact independent resolved-recovery archive inventory'
    foreach ($member in $members) {
        Assert-True ((Get-FileHash -LiteralPath (Join-Path $reference $member.Relative) -Algorithm SHA256).Hash -ceq $member.Hash) "Independent archive bytes: $($member.Relative)"
    }
    $controlHash = (Get-FileHash -LiteralPath $control -Algorithm SHA256).Hash
    Assert-True ((Get-FileHash -LiteralPath (Join-Path $reference 'keep.txt') -Algorithm SHA256).Hash -ceq $controlHash) 'Independent root control bytes'
    $protected = @(foreach ($path in @($original,$stage,$archived,$guard)) {
        [pscustomobject]@{ Path = $path; Relative = [IO.Path]::GetRelativePath($destination,$path)
            Hash = (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
            Identity = Get-SevenZipRecoveryFixtureIdentity -Path $path }
    })
    $before = @([IO.Directory]::EnumerateFileSystemEntries($destination,'*',[IO.SearchOption]::AllDirectories) |
        ForEach-Object { [IO.Path]::GetRelativePath($destination,$_) })
    $expectedBefore = @($directory) + @($protected | ForEach-Object { $_.Relative })
    Assert-True ((($before | Sort-Object -CaseSensitive) -join [char]0) -ceq
        (($expectedBefore | Sort-Object -CaseSensitive) -join [char]0)) 'Exact restored checkpoint inventory before F5'
    [pscustomobject]@{
        Archive = $archive; ArchiveHash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash
        Plugin = [IO.Path]::GetFullPath($module); Directory = $directory
        Target = $target; Archived = $archived; Blocked = $blocked; Members = $members
        Protected = $protected; Before = $expectedBefore; Control = $control; ControlHash = $controlHash
    }
}

function Test-SevenZipResolvedRecoveryHost {
    param([Parameter(Mandatory)]$Fixture)
    Assert-True ((Read-PanelPath) -ceq $source) 'Resolved recovery source panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $destination) 'Resolved recovery target panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $source) 'Resolved recovery active source panel'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFullname) -ceq $Fixture.Archive) 'Exact resolved recovery archive selected'
    Send-Keys '{ENTER}'
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited opening resolved recovery archive.' }
        if (Get-TestDialog) { throw "Unexpected resolved recovery archive dialog: $(Get-TestDialog)" }
        (Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive
    } 'Resolved recovery archive open'
    $process.Refresh()
    Assert-True (@($process.Modules | Where-Object {
        [string]::Equals($_.FileName,$Fixture.Plugin,[StringComparison]::OrdinalIgnoreCase)
    }).Count -eq 1) 'Exact built 7-Zip SPL loaded for resolved recovery'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq 'keep.txt') 'Unselected root control visible'
    Send-Keys '{UP}'
    Assert-True ((Read-FocusedFilename) -ceq $Fixture.Directory) 'Exact Unicode resolved-recovery directory selected'
    Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Exact resolved recovery archive panel before F5'
    $pidValue = [uint32]$process.Id
    [SalamanderGuiNative]::PostVerifiedLargeCopyCommand($mainWindowHandle,$pidValue)
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited before resolved recovery copy confirmation.' }
        [ZipHostDialogs]::TryConfirm($mainWindowHandle,$pidValue,$false,$destination,'',$Fixture.Directory)
    } 'Verified native resolved recovery directory copy dialog'
    if ($Fixture.Blocked) {
        $nl = [string][char]10
        $warning = @(
            'An archived recovery record protects this reserved artifact name.'
            ''
            ('\\?\' + $Fixture.Archived)
            ''
            'Selected destination:'
            ('\\?\' + $Fixture.Target)
            ''
            'The selected destination is a reserved recovery artifact name.'
            ''
            'No recovery files were changed. Inspect the record and files before retrying.'
        ) -join $nl
        $evidence = [pscustomobject]@{ Warning = [IntPtr]::Zero; Terminal = [IntPtr]::Zero; Text = '' }
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited before archived recovery warning.' }
            $evidence.Warning = [SalamanderGuiNative]::FindVerifiedRecoveryPrompt($mainWindowHandle,$pidValue,$warning)
            $evidence.Warning -ne [IntPtr]::Zero
        } 'Exact archived recovery warning before overwrite' -TimeoutSecondsOverride 60
        [SalamanderGuiNative]::ConfirmVerifiedRecoveryPrompt($mainWindowHandle,$pidValue,$evidence.Warning,$warning)
        Write-Host "PASS: exact archived recovery warning: $($Fixture.Target)"
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited before archived recovery terminal refusal.' }
            if ([SalamanderGuiNative]::FindVerifiedRecoveryPrompt($mainWindowHandle,$pidValue,$warning) -ne [IntPtr]::Zero) { return $false }
            $observed = [ZipHostDialogs]::ArchiveCopyError($mainWindowHandle,$pidValue)
            if (-not $observed) { return $false }
            $prefix = 'Copy Error | '
            if (-not $observed.StartsWith($prefix,[StringComparison]::Ordinal)) { throw "Unexpected terminal title: $observed" }
            $message = $observed.Substring($prefix.Length)
            if ($message.Replace(([string][char]13 + [char]10),$nl) -ceq $warning) { return $false }
            if (-not $message.Contains('0x00000050',[StringComparison]::OrdinalIgnoreCase) -or
                -not $message.TrimEnd().EndsWith('Archive: selected destination is a reserved archived recovery name',[StringComparison]::Ordinal)) {
                throw "Unexpected archived recovery terminal refusal: $observed"
            }
            $evidence.Terminal = [SalamanderGuiNative]::FindVerifiedRecoveryPrompt($mainWindowHandle,$pidValue,$message)
            $evidence.Text = $message
            $evidence.Terminal -ne [IntPtr]::Zero
        } 'Exact archived recovery terminal refusal' -TimeoutSecondsOverride 60
        [SalamanderGuiNative]::ConfirmVerifiedRecoveryPrompt($mainWindowHandle,$pidValue,$evidence.Terminal,$evidence.Text)
        Write-Host "PASS: exact archived recovery terminal refusal: $($evidence.Text)"
    }
    elseif ($SevenZipHostCase -eq 'ResolvedRecoveryOriginal') {
        $member = $Fixture.Members[0]
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited before ordinary overwrite decision.' }
            $errorText = [ZipHostDialogs]::ArchiveCopyError($mainWindowHandle,$pidValue)
            if ($errorText) { throw "Archived record incorrectly blocks restored original: $errorText" }
            [ZipHostDialogs]::TryArchiveOverwrite($mainWindowHandle,$pidValue,$member.Target,$member.Relative,'Yes')
        } 'Verified normal Yes decision for restored original' -TimeoutSecondsOverride 60
    }
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited during resolved recovery extraction.' }
        # The exact terminal text and its owned HWND were verified before
        # posting OK. Wait for that window to disappear; reading its child
        # labels during destruction can time out. Do not ignore other errors.
        if ($Fixture.Blocked -and [SalamanderGuiNative]::IsWindowVisible($evidence.Terminal)) { return $false }
        $errorText = [ZipHostDialogs]::ArchiveCopyError($mainWindowHandle,$pidValue)
        if ($errorText) {
            throw "Unexpected copy error during resolved recovery extraction: $errorText"
        }
        if (-not [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle) -or (Get-TestDialog) -or
            [ZipHostDialogs]::IsOnlyArchiveCopyProgress($mainWindowHandle,$pidValue)) { return $false }
        if ($Fixture.Blocked) { return $true }
        foreach ($member in $Fixture.Members) {
            if (-not [IO.File]::Exists($member.Target)) { return $false }
            try { if ((Get-FileHash -LiteralPath $member.Target -Algorithm SHA256).Hash -cne $member.Hash) { return $false } }
            catch [IO.IOException] { return $false }
        }
        return $true
    } 'Resolved recovery operation completed' -TimeoutSecondsOverride 60
    Wait-ForGuiResponsive
    $expected = @($Fixture.Before)
    if (-not $Fixture.Blocked) {
        foreach ($member in $Fixture.Members) {
            if ($expected -cnotcontains $member.Relative) { $expected += $member.Relative }
            Assert-True ((Get-FileHash -LiteralPath $member.Target -Algorithm SHA256).Hash -ceq $member.Hash) "Exact extracted ordinary member: $($member.Relative)"
        }
    }
    $actual = @([IO.Directory]::EnumerateFileSystemEntries($destination,'*',[IO.SearchOption]::AllDirectories) |
        ForEach-Object { [IO.Path]::GetRelativePath($destination,$_) })
    Assert-True ((($actual | Sort-Object -CaseSensitive) -join [char]0) -ceq
        (($expected | Sort-Object -CaseSensitive) -join [char]0)) 'Exact final resolved recovery inventory'
    foreach ($item in $Fixture.Protected) {
        if (-not $Fixture.Blocked -and $SevenZipHostCase -eq 'ResolvedRecoveryOriginal' -and $item.Path -ceq $Fixture.Target) { continue }
        Assert-True ((Get-FileHash -LiteralPath $item.Path -Algorithm SHA256).Hash -ceq $item.Hash) "Protected bytes unchanged: $($item.Relative)"
        Assert-True ((Get-SevenZipRecoveryFixtureIdentity -Path $item.Path) -ceq $item.Identity) "Protected identity unchanged: $($item.Relative)"
    }
    foreach ($member in $Fixture.Members) {
        Assert-True ((Get-FileHash -LiteralPath $member.Incoming -Algorithm SHA256).Hash -ceq $member.Hash) "Independent seed unchanged: $($member.Relative)"
    }
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Archive -Algorithm SHA256).Hash -ceq $Fixture.ArchiveHash) 'Resolved recovery source archive unchanged'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Control -Algorithm SHA256).Hash -ceq $Fixture.ControlHash) 'Unselected root control unchanged'
    Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Archive remains open after resolved recovery extraction'
    Write-Host "PASS: real 7-Zip F5 $SevenZipHostCase with exact inventory, SHA-256 and protected identities."
}

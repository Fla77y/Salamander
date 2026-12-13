#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
# Independent ASCII short-path ZIP write scenarios, using the existing GUI driver.
function Initialize-ZipHostMutation {
    if ($ZipHostMutation -ceq 'UnicodeDelete') { return (Initialize-ZipHostWideFixture) }
    if ($ZipHostMutation -in @('UnicodeCreate','UnicodeCreateLongTarget','UnicodeCreateLongSource','UnicodeCreateCancel','UnicodeCreateCollision')) {
        return (Initialize-ZipHostWideCreate -PathCase $ZipHostMutation)
    }
    if ($root -match '[^\x20-\x7e]' -or $root.Length -ge 200) {
        throw 'ZIP mutation baseline requires a short ASCII temporary path.'
    }
    $module = Join-Path (Split-Path -Parent $SalamanderExe) 'plugins\zip\zip.spl'
    if (-not (Test-Path -LiteralPath $module -PathType Leaf)) { throw "Missing built ZIP plugin: $module" }
    $null = [IO.Directory]::CreateDirectory($destination)
    $seed = [IO.Directory]::CreateDirectory((Join-Path $root 'zip-seed')).FullName
    $member = if ($ZipHostMutation -ceq 'UnicodeAdd') {
        'payload-' + [char]0x6771 + [char]0x4EAC + [char]::ConvertFromUtf32(0x1F600) + '-e' + [char]0x0301 + '.txt'
    } else { 'payload.txt' }
    $keep = 'keep.txt'
    $archive = if ($ZipHostMutation -eq 'Delete') { Join-Path $source 'fixture.zip' } else { Join-Path $destination 'fixture.zip' }
    $disk = Join-Path $source $member
    $keepPath = Join-Path $seed $keep
    $old = Join-Path $seed 'payload.txt'
    [IO.File]::WriteAllText($keepPath, ('KEEP-UNCHANGED-0123456789' * 512), [Text.Encoding]::ASCII)
    [IO.File]::WriteAllText($old, ('OLD-PAYLOAD-abcdef' * 512), [Text.Encoding]::ASCII)
    $expected = [ordered]@{}
    if ($ZipHostMutation -ne 'Create') {
        $args7z = @('a','-tzip','-mm=Deflate','-bd',$archive,$keep)
        if ($ZipHostMutation -in @('Replace','Delete')) { $args7z += $member }
        $null = Invoke-ZipHostFixtureTool -Arguments $args7z -Directory $seed
        $null = Invoke-ZipHostFixtureTool -Arguments @('t','-bd',$archive) -Directory $seed
        $expected[$keep] = (Get-FileHash -LiteralPath $keepPath -Algorithm SHA256).Hash
    }
    if ($ZipHostMutation -ne 'Delete') {
        [IO.File]::WriteAllText($disk, ('NEW-PAYLOAD-9876543210' * 1024), [Text.Encoding]::ASCII)
        $expected[$member] = (Get-FileHash -LiteralPath $disk -Algorithm SHA256).Hash
    }
    $before = if ([IO.File]::Exists($archive)) { (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash } else { '' }
    [pscustomobject]@{
        Archive = $archive; Member = $member; Disk = $disk; Plugin = [IO.Path]::GetFullPath($module)
        Expected = $expected; Before = $before; Seed = $seed
        KeepHash = (Get-FileHash -LiteralPath $keepPath -Algorithm SHA256).Hash
        OldHash = (Get-FileHash -LiteralPath $old -Algorithm SHA256).Hash
    }
}

function Assert-ZipMutationContents {
    param([Parameter(Mandatory)]$Fixture)
    $null = Invoke-ZipHostFixtureTool -Arguments @('t','-bd',$Fixture.Archive) -Directory $Fixture.Seed
    if ($ZipHostMutation -ceq 'UnicodeAdd') {
        $central = [IO.Compression.ZipFile]::OpenRead($Fixture.Archive)
        try { $members = @($central.Entries | ForEach-Object FullName) }
        finally { $central.Dispose() }
    } else {
        $listing = Invoke-ZipHostFixtureTool -Arguments @('l','-slt',$Fixture.Archive) -Directory $Fixture.Seed
        # Exclude the archive header, then require exactly the expected member
        # names (including duplicate detection); do not trust extraction alone.
        $parts = @($listing -split '(?m)^----------\r?$')
        if ($parts.Count -ne 2) { throw '7-Zip member listing is not recognized.' }
        $members = @([regex]::Matches($parts[1], '(?m)^Path = ([^\r\n]+)') | ForEach-Object { $_.Groups[1].Value })
    }
    $expectedNames = @($Fixture.Expected.Keys | Sort-Object)
    Assert-True ($members.Count -eq $expectedNames.Count -and
        (($members | Sort-Object) -join [char]0) -ceq ($expectedNames -join [char]0)) 'Exact ZIP member set without duplicates'
    $verify = [IO.Directory]::CreateDirectory((Join-Path $root 'zip-verify')).FullName
    $null = Invoke-ZipHostFixtureTool -Arguments @('x','-bd','-y',"-o$verify",$Fixture.Archive) -Directory $Fixture.Seed
    foreach ($name in $expectedNames) {
        $path = Join-Path $verify $name
        Assert-True ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ceq $Fixture.Expected[$name]) "ZIP member SHA-256: $name"
    }
    Assert-True (@(Get-ChildItem -LiteralPath $verify -Force).Count -eq $expectedNames.Count) 'Only intended members independently extracted'
    Assert-True ((Get-FileHash -LiteralPath (Join-Path $Fixture.Seed 'keep.txt') -Algorithm SHA256).Hash -ceq $Fixture.KeepHash) 'Independent keep fixture unchanged'
    Assert-True ((Get-FileHash -LiteralPath (Join-Path $Fixture.Seed 'payload.txt') -Algorithm SHA256).Hash -ceq $Fixture.OldHash) 'Independent old payload unchanged'
    if ($ZipHostMutation -ne 'Delete') {
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Disk -Algorithm SHA256).Hash -ceq $Fixture.Expected[$Fixture.Member]) 'Original disk source preserved'
    }
}

# Completion polling must not deny the plugin write/delete sharing while
# the main window is transiently enabled between its modal dialogs.
# This is only an observation; Assert-ZipMutationContents still independently
# checks the completed archive with 7-Zip and the exact expected SHA-256 values.
function Get-ZipMutationObservationHash([string]$Path) {
    $stream = [IO.File]::Open($Path, [IO.FileMode]::Open, [IO.FileAccess]::Read,
        ([IO.FileShare]::ReadWrite -bor [IO.FileShare]::Delete))
    try {
        return (Get-FileHash -InputStream $stream -Algorithm SHA256).Hash
    }
    finally {
        $stream.Dispose()
    }
}

function Test-ZipHostMutation {
    param([Parameter(Mandatory)]$Fixture)
    if ($ZipHostMutation -ceq 'UnicodeDelete') { Test-ZipHostWideDeletion -Fixture $Fixture; return }
    if ($ZipHostMutation -in @('UnicodeCreate','UnicodeCreateLongTarget','UnicodeCreateLongSource','UnicodeCreateCancel','UnicodeCreateCollision')) {
        Test-ZipHostWideCreate -Fixture $Fixture
        return
    }
    Assert-True ((Read-PanelPath) -ceq $source) 'ZIP mutation source panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $destination) 'ZIP mutation destination panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $source) 'ZIP mutation source active'
    Send-Keys '{END}'
    if ($ZipHostMutation -eq 'Delete') {
        Assert-True ((Read-FocusedFullname) -ceq $Fixture.Archive) 'Exact disposable ZIP selected for deletion test'
        Send-Keys '{ENTER}'
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited opening ZIP.' }
            if (Get-TestDialog) { throw "ZIP open dialog: $(Get-TestDialog)" }
            (Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive
        } 'exact ZIP archive panel'
        Send-Keys '{END}'
        Assert-True ((Read-FocusedFilename) -ceq $Fixture.Member) 'Exact disposable archive member selected'
        Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Exact ZIP archive before F8'
        [SalamanderGuiNative]::PostVerifiedDirectoryDeleteCommand($mainWindowHandle, [uint32]$process.Id)
        $phases = @('Delete')
    }
    else {
        Assert-True ((Read-FocusedFullname) -ceq $Fixture.Disk) 'Exact source file before pack'
        Assert-True ((Read-FocusedFilename) -ceq $Fixture.Member) 'Exact source leaf before pack'
        [ZipHostDialogs]::PostPack($mainWindowHandle, [uint32]$process.Id)
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited before Pack dialog.' }
            [ZipHostDialogs]::TryMutation($mainWindowHandle, [uint32]$process.Id, 'Pack', $Fixture.Archive, $Fixture.Member, $Fixture.Disk)
        } 'verified Pack dialog with ZIP plugin and exact destination'
        $phases = @('Options')
        if ($ZipHostMutation -in @('Add','Replace','UnicodeAdd')) { $phases = @('Add') + $phases }
        if ($ZipHostMutation -eq 'Replace') { $phases += 'Replace' }
    }
    $seen = [Collections.Generic.HashSet[string]]::new()
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited during ZIP mutation.' }
        if ($ZipHostMutation -ceq 'UnicodeAdd' -and [ZipHostDialogs]::TryMutation(
            $mainWindowHandle, [uint32]$process.Id, 'CreateCollision', $Fixture.Archive, $Fixture.Member, $Fixture.Disk)) {
            Assert-True ((Get-FileHash -LiteralPath $Fixture.Archive -Algorithm SHA256).Hash -ceq $Fixture.Before) 'Refused UnicodeAdd preserved the existing archive'
            Assert-True ((Get-FileHash -LiteralPath $Fixture.Disk -Algorithm SHA256).Hash -ceq $Fixture.Expected[$Fixture.Member]) 'Refused UnicodeAdd preserved the original source'
            throw 'ZIP refused explicit Unicode Add with ERROR_ALREADY_EXISTS before offering the original Add/Overwrite choice.'
        }
        foreach ($phase in $phases) {
            if (-not $seen.Contains($phase) -and
                [ZipHostDialogs]::TryMutation($mainWindowHandle, [uint32]$process.Id, $phase, $Fixture.Archive, $Fixture.Member, $Fixture.Disk)) {
                [void]$seen.Add($phase)
                Write-Host "ZIP mutation confirmed: $phase"
            }
        }
        if (-not [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle) -or
            -not [IO.File]::Exists($Fixture.Archive)) { return $false }
        try {
            (Get-ZipMutationObservationHash $Fixture.Archive) -cne $Fixture.Before
        }
        catch [IO.IOException] { return $false }
    } "ZIP $ZipHostMutation archive change and enabled host" -TimeoutSecondsOverride 60
    Wait-ForGuiResponsive
    $process.Refresh()
    Assert-True (@($process.Modules | Where-Object {
        [string]::Equals($_.FileName, $Fixture.Plugin, [StringComparison]::OrdinalIgnoreCase)
    }).Count -eq 1) 'Exact built ZIP plugin loaded'
    if ($ZipHostMutation -ceq 'UnicodeAdd') {
        Assert-True ($seen.Contains('Add') -and $seen.Contains('Options')) 'UnicodeAdd used the original Add choice and ZIP options'
    }
    Assert-ZipMutationContents -Fixture $Fixture
    Write-Host "PASS: real ZIP plugin $ZipHostMutation with independent member and SHA-256 verification."
}

# New W-panel F8 contract, independent of the four legacy mutation cases.
# Reuse the proven 7-Zip-created Unicode fixture, including its long control.
function Test-ZipHostWideDeletion {
    param([Parameter(Mandatory)]$Fixture)
    Assert-True ((Read-PanelPath) -ceq $source) 'Unicode ZIP deletion source panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $destination) 'Unicode ZIP deletion destination panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $source) 'Unicode ZIP deletion source active'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFullname) -ceq $Fixture.Archive) 'Exact disposable Unicode ZIP selected'
    Send-Keys '{ENTER}'
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited opening Unicode ZIP.' }
        if (Get-TestDialog) { throw "Unicode ZIP open displayed a dialog: $(Get-TestDialog)" }
        (Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive
    } 'Unicode ZIP archive panel open for deletion'
    $process.Refresh()
    Assert-True (@($process.Modules | Where-Object {
        [string]::Equals($_.FileName, $Fixture.Plugin, [StringComparison]::OrdinalIgnoreCase)
    }).Count -eq 1) 'Exact built ZIP SPL loaded before Unicode deletion'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq $Fixture.Leaf) 'Exact Unicode ZIP deletion member'
    Send-Keys '{UP}'
    Assert-True ((Read-FocusedFilename) -ceq $Fixture.Control) 'Exact unselected long Unicode ZIP control'
    Send-Keys '{DOWN}'
    Assert-True ((Read-FocusedFilename) -ceq $Fixture.Leaf) 'Exact Unicode ZIP deletion member reselected'
    Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Exact disposable ZIP before F8'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Archive -Algorithm SHA256).Hash -ceq $Fixture.ArchiveHash) 'Original ZIP unchanged before F8'
    [SalamanderGuiNative]::PostVerifiedDirectoryDeleteCommand($mainWindowHandle, [uint32]$process.Id)
    try {
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited before Unicode ZIP delete confirmation.' }
            [ZipHostDialogs]::TryMutation($mainWindowHandle, [uint32]$process.Id, 'Delete', $Fixture.Archive, $Fixture.Leaf, $Fixture.SourceFile)
        } 'verified Unicode ZIP delete confirmation with exact member'
    }
    catch {
        $dialog = Get-TestDialog
        Write-Host "Unicode ZIP F8 dialog: $dialog"
        if ([IO.File]::Exists($Fixture.Archive)) {
            Write-Host "Unicode ZIP archive unchanged: $((Get-ZipMutationObservationHash $Fixture.Archive) -ceq $Fixture.ArchiveHash)"
        }
        throw
    }
    Wait-Until {
        if ($process.HasExited) { throw 'Host exited during Unicode ZIP deletion.' }
        if (-not [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle) -or
            -not [IO.File]::Exists($Fixture.Archive)) { return $false }
        try { (Get-ZipMutationObservationHash $Fixture.Archive) -cne $Fixture.ArchiveHash }
        catch [IO.IOException] { return $false }
    } 'Unicode ZIP delete archive change and enabled host' -TimeoutSecondsOverride 60
    Wait-ForGuiResponsive
    $null = Invoke-ZipHostFixtureTool -Arguments @('t','-bd',$Fixture.Archive) -Directory $root
    # Check the central directory separately from independent 7-Zip extraction:
    # extracting alone could hide duplicate or unexpectedly removed entries.
    $archiveRead = [IO.Compression.ZipFile]::OpenRead($Fixture.Archive)
    try {
        $names = @($archiveRead.Entries | ForEach-Object FullName)
        Assert-True ($names.Count -eq 1 -and $names[0] -ceq $Fixture.Control) 'Exact remaining Unicode ZIP member without duplicates'
    }
    finally { $archiveRead.Dispose() }
    $verify = [IO.Directory]::CreateDirectory((Join-Path $root 'zip-wide-delete-verify')).FullName
    $null = Invoke-ZipHostFixtureTool -Arguments @('x','-bd','-y',"-o$verify",$Fixture.Archive) -Directory $root
    $names = @([IO.Directory]::EnumerateFileSystemEntries($verify) | ForEach-Object { [IO.Path]::GetFileName($_) })
    Assert-True ($names.Count -eq 1 -and $names[0] -ceq $Fixture.Control) 'Only unselected control independently extracted'
    Assert-True ((Get-FileHash -LiteralPath (Join-Path $verify $Fixture.Control) -Algorithm SHA256).Hash -ceq $Fixture.ControlHash) 'Remaining ZIP member SHA-256 unchanged'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.SourceFile -Algorithm SHA256).Hash -ceq $Fixture.PayloadHash) 'Independent deleted-member source unchanged'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.ControlFile -Algorithm SHA256).Hash -ceq $Fixture.ControlHash) 'Independent control source unchanged'
    Assert-True ((Read-PanelPath).TrimEnd([char]92) -ceq $Fixture.Archive) 'Archive panel retained after F8'
    Send-Keys '{END}'
    Assert-True ((Read-FocusedFilename) -ceq $Fixture.Control) 'Refreshed panel shows exact remaining member'
    Write-Host 'PASS: real ZIP Unicode F8 deletion with exact remaining member and SHA-256 integrity.'
}


# Independent disk-to-ZIP W creation contract. Existing mutation scenarios
# retain their original fixtures, paths, dialog checks and assertions.
function Initialize-ZipHostWideCreate {
    param([Parameter(Mandatory)][ValidateSet('UnicodeCreate','UnicodeCreateLongTarget','UnicodeCreateLongSource','UnicodeCreateCancel','UnicodeCreateCollision')][string]$PathCase)
    if ($root -match '[^\x20-\x7e]' -or $root.Length -ge 200) { throw 'ZIP UnicodeCreate requires a short ASCII fixture root.' }
    $module = Join-Path (Split-Path -Parent $SalamanderExe) 'plugins\zip\zip.spl'
    if (-not (Test-Path -LiteralPath $module -PathType Leaf)) { throw "Missing built ZIP plugin: $module" }
    if (-not (Test-Path -LiteralPath $ZipHostSevenZip -PathType Leaf)) { throw 'Missing independent fixture tool.' }
    $null = [IO.Directory]::CreateDirectory($destination)
    $member = 'payload-' + [char]0x6771 + [char]0x4EAC + [char]::ConvertFromUtf32(0x1F600) + '-e' + [char]0x0301 + '.txt'
    $sourcePanel = $source
    $archive = Join-Path $destination 'fixture.zip'
    if ($PathCase -ne 'UnicodeCreate') {
        $parent = if ($PathCase -eq 'UnicodeCreateLongSource') { $source } else { $destination }
        foreach ($index in 1..4) {
            $segment = 'zip-' + [char]0x6771 + '-' + $index + '-' + ('x' * 64)
            $parent = [IO.Directory]::CreateDirectory((Join-Path $parent $segment)).FullName
        }
        if ($PathCase -eq 'UnicodeCreateLongSource') {
            $sourcePanel = $parent
            Assert-True ($sourcePanel.Length -gt 260) 'UnicodeCreate source panel exceeds MAX_PATH'
        } else {
            $archive = Join-Path $parent ([IO.Path]::ChangeExtension($member, '.zip'))
            Assert-True ($archive.Length -gt 260) 'UnicodeCreate target exceeds MAX_PATH'
        }
    }
    $disk = Join-Path $sourcePanel $member
    $control = Join-Path $sourcePanel 'keep.txt'
    [IO.File]::WriteAllText($disk, ('UNICODE-ZIP-CREATE-0123456789' * 4096), [Text.Encoding]::ASCII)
    [IO.File]::WriteAllText($control, 'unselected source control', [Text.Encoding]::ASCII)
    Assert-True (-not [IO.File]::Exists($archive)) 'Fresh UnicodeCreate archive target'
    $collisionSeed = $null
    $collisionHash = $null
    if ($PathCase -eq 'UnicodeCreateCollision') {
        $collisionSeed = Join-Path $root 'collision-seed.zip'
        $seedArchive = [IO.Compression.ZipFile]::Open($collisionSeed, [IO.Compression.ZipArchiveMode]::Create)
        try {
            $entry = $seedArchive.CreateEntry('keep.txt').Open()
            try { $entry.WriteByte(42) }
            finally { $entry.Dispose() }
        }
        finally { $seedArchive.Dispose() }
        $collisionHash = (Get-FileHash -LiteralPath $collisionSeed -Algorithm SHA256).Hash
    }
    [pscustomobject]@{
        Archive = $archive; Member = $member; Disk = $disk; Control = $control; SourcePanel = $sourcePanel
        CollisionSeed = $collisionSeed; CollisionHash = $collisionHash
        Plugin = [IO.Path]::GetFullPath($module)
        PayloadHash = (Get-FileHash -LiteralPath $disk -Algorithm SHA256).Hash
        ControlHash = (Get-FileHash -LiteralPath $control -Algorithm SHA256).Hash
    }
}

function Test-ZipHostWideCreate {
    param([Parameter(Mandatory)]$Fixture)
    $ordinal = [StringComparison]::Ordinal
    Assert-True ((Read-PanelPath) -ceq $source) 'UnicodeCreate source panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $destination) 'UnicodeCreate destination panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $source) 'UnicodeCreate source active'
    if ($Fixture.SourcePanel -cne $source) {
        Go-ToPath $Fixture.SourcePanel
        Assert-True ([string]::Equals((Read-PanelPath), $Fixture.SourcePanel, $ordinal)) 'Exact long Unicode source panel before pack'
    }
    Send-Keys '{END}'
    Assert-True ([string]::Equals((Read-FocusedFullname), $Fixture.Disk, $ordinal)) 'Exact UTF-16 disk source before pack'
    Assert-True ([string]::Equals((Read-FocusedFilename), $Fixture.Member, $ordinal)) 'Exact UTF-16 disk leaf before pack'
    Send-Keys '{UP}'
    Assert-True ([string]::Equals((Read-FocusedFullname), $Fixture.Control, $ordinal)) 'Exact unselected disk control'
    Send-Keys '{DOWN}'
    Assert-True ([string]::Equals((Read-FocusedFullname), $Fixture.Disk, $ordinal)) 'Exact Unicode disk source reselected'
    $archiveParent = [IO.Path]::GetDirectoryName($Fixture.Archive)
    Assert-True (@([IO.Directory]::EnumerateFileSystemEntries($archiveParent)).Count -eq 0) 'Fresh empty UnicodeCreate destination'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Disk -Algorithm SHA256).Hash -ceq $Fixture.PayloadHash) 'Original Unicode source unchanged before pack'
    $cancel = $ZipHostMutation -ceq 'UnicodeCreateCancel'
    $collision = $ZipHostMutation -ceq 'UnicodeCreateCollision'
    $optionsPhase = if ($cancel) { 'OptionsCancel' } else { 'Options' }
    [ZipHostDialogs]::PostPack($mainWindowHandle, [uint32]$process.Id)
    try {
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited before UnicodeCreate Pack dialog.' }
            [ZipHostDialogs]::TryMutation($mainWindowHandle, [uint32]$process.Id, 'Pack', $Fixture.Archive, $Fixture.Member, $Fixture.Disk)
        } 'verified UnicodeCreate Pack dialog with exact member and ZIP destination'
        if ($collision) {
            Wait-Until {
                if ($process.HasExited) { throw 'Host exited before observing the ZIP options.' }
                [ZipHostDialogs]::TryMutation($mainWindowHandle, [uint32]$process.Id, 'OptionsObserve', $Fixture.Archive, $Fixture.Member, $Fixture.Disk)
            } 'verified ZIP options before introducing the competing target'
            [IO.File]::Copy($Fixture.CollisionSeed, $Fixture.Archive, $false)
        }
        Wait-Until {
            if ($process.HasExited) { throw 'Host exited before UnicodeCreate ZIP options.' }
            [ZipHostDialogs]::TryMutation($mainWindowHandle, [uint32]$process.Id, $optionsPhase, $Fixture.Archive, $Fixture.Member, $Fixture.Disk)
        } "verified UnicodeCreate ZIP $optionsPhase dialog"
        if ($collision) {
            Wait-Until {
                if ($process.HasExited) { throw 'Host exited before reporting the target collision.' }
                [ZipHostDialogs]::TryMutation($mainWindowHandle, [uint32]$process.Id, 'CreateCollision', $Fixture.Archive, $Fixture.Member, $Fixture.Disk)
            } 'verified Pack dialog reported ERROR_ALREADY_EXISTS'
        }
        if ($cancel -or $collision) {
            Wait-Until {
                if ($process.HasExited) { throw 'Host exited after refusing UnicodeCreate.' }
                [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle) -and -not (Get-TestDialog)
            } 'UnicodeCreate modal sequence closed without publication'
        } else {
            Wait-Until {
                if ($process.HasExited) { throw 'Host exited during UnicodeCreate.' }
                [SalamanderGuiNative]::IsWindowEnabled($mainWindowHandle) -and [IO.File]::Exists($Fixture.Archive)
            } 'UnicodeCreate archive published and host enabled' -TimeoutSecondsOverride 60
        }
    }
    catch {
        Write-Host "UnicodeCreate dialog: $(Get-TestDialog)"
        Write-Host "UnicodeCreate target exists: $([IO.File]::Exists($Fixture.Archive))"
        if ([IO.File]::Exists($Fixture.Disk)) {
            Write-Host "UnicodeCreate source unchanged: $((Get-FileHash -LiteralPath $Fixture.Disk -Algorithm SHA256).Hash -ceq $Fixture.PayloadHash)"
        }
        throw
    }
    Wait-ForGuiResponsive
    $process.Refresh()
    Assert-True (@($process.Modules | Where-Object {
        [string]::Equals($_.FileName, $Fixture.Plugin, [StringComparison]::OrdinalIgnoreCase)
    }).Count -eq 1) 'Exact built ZIP SPL loaded for UnicodeCreate'
    if ($collision) {
        $entries = @([IO.Directory]::EnumerateFileSystemEntries($archiveParent))
        Assert-True ($entries.Count -eq 1 -and [string]::Equals($entries[0], $Fixture.Archive, $ordinal)) 'Only the competing archive exists at the exact W destination'
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Archive -Algorithm SHA256).Hash -ceq $Fixture.CollisionHash) 'Competing ZIP archive SHA-256 unchanged'
        $null = Invoke-ZipHostFixtureTool -Arguments @('t','-bd',$Fixture.Archive) -Directory $root
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Disk -Algorithm SHA256).Hash -ceq $Fixture.PayloadHash) 'UnicodeCreate collision preserved source bytes'
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Control -Algorithm SHA256).Hash -ceq $Fixture.ControlHash) 'UnicodeCreate collision preserved control bytes'
        Write-Host "PASS: real ZIP UnicodeCreateCollision preserved the competing archive at the $($Fixture.Archive.Length)-unit target."
        return
    }
    if ($cancel) {
        Assert-True (@([IO.Directory]::EnumerateFileSystemEntries($archiveParent)).Count -eq 0) 'Cancelled UnicodeCreate left no target or staging file'
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Disk -Algorithm SHA256).Hash -ceq $Fixture.PayloadHash) 'Cancelled UnicodeCreate preserved source bytes'
        Assert-True ((Get-FileHash -LiteralPath $Fixture.Control -Algorithm SHA256).Hash -ceq $Fixture.ControlHash) 'Cancelled UnicodeCreate preserved control bytes'
        Assert-True ([string]::Equals((Read-FocusedFullname), $Fixture.Disk, $ordinal)) 'Cancelled UnicodeCreate preserved the exact focused source'
        Write-Host "PASS: real ZIP UnicodeCreateCancel left the $($Fixture.Archive.Length)-unit target path empty and all source bytes intact."
        return
    }
    $null = Invoke-ZipHostFixtureTool -Arguments @('t','-bd',$Fixture.Archive) -Directory $root
    $archiveRead = [IO.Compression.ZipFile]::OpenRead($Fixture.Archive)
    try {
        $names = @($archiveRead.Entries | ForEach-Object FullName)
        Assert-True ($names.Count -eq 1 -and [string]::Equals($names[0], $Fixture.Member, $ordinal)) 'Exact Unicode ZIP central member without duplicates or aliases'
    }
    finally { $archiveRead.Dispose() }
    $verify = [IO.Directory]::CreateDirectory((Join-Path $root 'zip-wide-create-verify')).FullName
    $null = Invoke-ZipHostFixtureTool -Arguments @('x','-bd','-y',"-o$verify",$Fixture.Archive) -Directory $root
    $names = @([IO.Directory]::EnumerateFileSystemEntries($verify) | ForEach-Object { [IO.Path]::GetFileName($_) })
    Assert-True ($names.Count -eq 1 -and [string]::Equals($names[0], $Fixture.Member, $ordinal)) 'Only exact Unicode member independently extracted'
    Assert-True ((Get-FileHash -LiteralPath (Join-Path $verify $Fixture.Member) -Algorithm SHA256).Hash -ceq $Fixture.PayloadHash) 'Created Unicode ZIP member SHA-256'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Disk -Algorithm SHA256).Hash -ceq $Fixture.PayloadHash) 'Original Unicode disk source preserved'
    Assert-True ((Get-FileHash -LiteralPath $Fixture.Control -Algorithm SHA256).Hash -ceq $Fixture.ControlHash) 'Unselected disk control preserved'
    Assert-True (@([IO.Directory]::EnumerateFileSystemEntries($archiveParent)).Count -eq 1) 'No additional files in the ZIP destination'
    Write-Host "PASS: real ZIP $ZipHostMutation with exact UTF-16 member, $($Fixture.Disk.Length)-unit source path, $($Fixture.Archive.Length)-unit target path and independent SHA-256 verification."
}

# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
# Invoked only by the isolated real-host GUI test driver.

function New-RecursiveUnicodeFilterFixture {
    param([string]$Source, [string]$Destination)
    $target = $Destination
    foreach ($component in @(('a' * 100), ('b' * 100), ('c' * 100))) {
        $target = Join-Path $target $component
    }
    [void][IO.Directory]::CreateDirectory($target)
    Assert-True ($target.Length -gt 260) 'Recursive F5 target forces the wide path'
    $name = 'Tree-filter-東京-😀'
    $emptyName = 'Tree-filter-empty-大阪-😀'
    $root = Join-Path $Source $name
    $emptyRoot = Join-Path $Source $emptyName
    $deep1 = '入' * 120
    $deep2 = Join-Path $deep1 ('出' * 120)
    $keep = Join-Path $deep2 'keep-😀.txt'
    $locked = Join-Path $deep2 'locked.skip.txt'
    $files = [ordered]@{}
    $files[$keep] = [byte[]]@(1, 0, 254, 7)
    $files[$locked] = [byte[]]@(42, 0, 8)
    $files['ignored.bin'] = [byte[]]@(17, 18)
    $files['filtered\ignored.skip.txt'] = [byte[]]@(99)
    $dirs = @($deep1, $deep2, 'empty', 'filtered')
    foreach ($dir in $dirs) { [void][IO.Directory]::CreateDirectory((Join-Path $root $dir)) }
    foreach ($entry in $files.GetEnumerator()) {
        [IO.File]::WriteAllBytes((Join-Path $root $entry.Key), $entry.Value)
    }
    [void][IO.Directory]::CreateDirectory((Join-Path $emptyRoot 'nested'))
    [IO.File]::WriteAllBytes((Join-Path $emptyRoot 'nested\ignored.bin'), [byte[]]@(11, 0, 12))
    Assert-True ((Join-Path $root $keep).Length -gt 260) 'Recursive F5 fixture contains a long source file'
    [pscustomobject]@{
        Target = $target; Name = $name; EmptyName = $emptyName; Root = $root
        EmptyRoot = $emptyRoot; Keep = $keep; Locked = $locked
        Files = $files; Dirs = $dirs; RetainedDirs = @($deep1, $deep2)
    }
}

function Assert-RecursiveFilterTree {
    param([string]$Root, [System.Collections.IDictionary]$Files, [string[]]$Directories)
    Assert-True ([IO.Directory]::Exists($Root)) "Expected tree exists: $Root"
    $observedFiles = @([IO.Directory]::EnumerateFiles($Root, '*', [IO.SearchOption]::AllDirectories) |
        ForEach-Object { [IO.Path]::GetRelativePath($Root, $_) })
    $observedDirs = @([IO.Directory]::EnumerateDirectories($Root, '*', [IO.SearchOption]::AllDirectories) |
        ForEach-Object { [IO.Path]::GetRelativePath($Root, $_) })
    Assert-True ($observedFiles.Count -eq $Files.Count) 'Exact recursive file count'
    Assert-True ($observedDirs.Count -eq $Directories.Count) 'Exact recursive directory count'
    foreach ($entry in $Files.GetEnumerator()) {
        Assert-True ($observedFiles -ccontains $entry.Key) "Exact retained file name: $($entry.Key)"
        Assert-True ([Linq.Enumerable]::SequenceEqual[byte](
            [IO.File]::ReadAllBytes((Join-Path $Root $entry.Key)), [byte[]]$entry.Value)) "Exact bytes: $($entry.Key)"
    }
    foreach ($dir in $Directories) {
        Assert-True ($observedDirs -ccontains $dir) "Exact retained directory name: $dir"
    }
}

function Invoke-RecursiveFilterF5 {
    param([string]$Name, [string]$SourceRoot, [string]$Target)
    Focus-DirectoryRow -Name $Name
    Assert-True ((Read-FocusedFullname) -ceq $SourceRoot) 'Recursive F5 source identity verified'
    Send-Keys '{F5}'
    $observed = @{ Dialog = $null }
    Wait-Until {
        $observed.Dialog = Get-TestDialog
        -not [string]::IsNullOrEmpty($observed.Dialog)
    } 'Recursive Unicode F5 confirmation'
    Assert-True ($observed.Dialog -match 'Copy this Unicode directory' -and
        $observed.Dialog.Contains($Name) -and $observed.Dialog.Contains($Target)) 'Exact source and target confirmation'
    Send-Keys '{ENTER}'
}

function Test-RecursiveUnicodeFilterGui {
    param([object]$Fixture, [string]$Mode, [string]$Source)
    Send-Keys '{TAB}'
    Go-ToPath $Fixture.Target
    Assert-True ((Read-PanelPath) -ceq $Fixture.Target) 'Recursive F5 target panel verified'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $Source) 'Recursive F5 source panel verified'
    $copy = Join-Path $Fixture.Target $Fixture.Name
    $lockedFile = [IO.File]::Open((Join-Path $Fixture.Root $Fixture.Locked),
        [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::None)
    try {
        Invoke-RecursiveFilterF5 -Name $Fixture.Name -SourceRoot $Fixture.Root -Target $Fixture.Target
        Wait-Until { [IO.File]::Exists((Join-Path $copy $Fixture.Keep)) -and
            [string]::IsNullOrEmpty((Get-TestDialog)) } 'Filtered recursive F5 publication'
    }
    finally { $lockedFile.Dispose() }
    $expected = [ordered]@{}
    $expected[$Fixture.Keep] = $Fixture.Files[$Fixture.Keep]
    $expectedDirs = if ($Mode -eq 'SkipEmpty') { $Fixture.RetainedDirs } else { $Fixture.Dirs }
    Assert-RecursiveFilterTree -Root $copy -Files $expected -Directories $expectedDirs
    Assert-RecursiveFilterTree -Root $Fixture.Root -Files $Fixture.Files -Directories $Fixture.Dirs

    $emptyCopy = Join-Path $Fixture.Target $Fixture.EmptyName
    Invoke-RecursiveFilterF5 -Name $Fixture.EmptyName -SourceRoot $Fixture.EmptyRoot -Target $Fixture.Target
    if ($Mode -eq 'SkipEmpty') {
        Wait-Until { (Get-TestDialog) -match 'No files or nonempty directories match the saved transfer filters' } 'All-excluded recursive no-op'
        Send-Keys '{ENTER}'
        Wait-Until { [string]::IsNullOrEmpty((Get-TestDialog)) } 'No-op dialog dismissed'
        Assert-True (-not [IO.Directory]::Exists($emptyCopy)) 'All-excluded tree not published'
        $expectedRoots = @($Fixture.Name)
    }
    else {
        Wait-Until { [IO.Directory]::Exists($emptyCopy) -and
            [string]::IsNullOrEmpty((Get-TestDialog)) } 'All-excluded tree preserves directories'
        Assert-RecursiveFilterTree -Root $emptyCopy -Files @{} -Directories @('nested')
        $expectedRoots = @($Fixture.Name, $Fixture.EmptyName)
    }
    Assert-RecursiveFilterTree -Root $Fixture.EmptyRoot -Files @{ 'nested\ignored.bin' = [byte[]]@(11, 0, 12) } -Directories @('nested')
    $actualRoots = @([IO.Directory]::EnumerateFileSystemEntries($Fixture.Target) |
        ForEach-Object { [IO.Path]::GetFileName($_) })
    Assert-True ($actualRoots.Count -eq $expectedRoots.Count) 'No extra target files or staging trees'
    foreach ($expectedRoot in $expectedRoots) {
        Assert-True ($actualRoots -ccontains $expectedRoot) "Exact published root: $expectedRoot"
    }
}

# Independent additional contract; no changes to the existing filter cases.
function Test-RecursiveUnicodeDirectoryTimeGui {
    param([object]$Fixture, [string]$Source)
    $times = [ordered]@{}
    $index = 0
    foreach ($relative in (@('') + $Fixture.Dirs)) {
        $path = if ($relative -eq '') { $Fixture.Root } else { Join-Path $Fixture.Root $relative }
        $stamp = [DateTime]::new(2004,5,1,10,20,30,[DateTimeKind]::Utc).AddDays($index)
        $index++
        [IO.Directory]::SetLastWriteTimeUtc($path, $stamp)
        Assert-True ([IO.Directory]::GetLastWriteTimeUtc($path) -eq $stamp) "Seed distinct last-write: $relative"
        $times[$relative] = $stamp
    }
    Test-RecursiveUnicodeFilterGui -Fixture $Fixture -Mode 'KeepEmpty' -Source $Source
    $copyRoot = Join-Path $Fixture.Target $Fixture.Name
    foreach ($entry in $times.GetEnumerator()) {
        $original = if ($entry.Key -eq '') { $Fixture.Root } else { Join-Path $Fixture.Root $entry.Key }
        $copied = if ($entry.Key -eq '') { $copyRoot } else { Join-Path $copyRoot $entry.Key }
        Assert-True ([IO.Directory]::GetLastWriteTimeUtc($original) -eq $entry.Value) "Source last-write unchanged: $($entry.Key)"
        Assert-True ([IO.Directory]::GetLastWriteTimeUtc($copied) -eq $entry.Value) "Copied exact last-write: $($entry.Key)"
    }
}


# Separate regression for the ordinary directory flags used by the legacy worker.
function Test-RecursiveUnicodeDirectoryAttributesGui {
    param([object]$Fixture, [string]$Source)
    $mask = [IO.FileAttributes]::Hidden -bor [IO.FileAttributes]::System -bor [IO.FileAttributes]::Archive
    $flags = [ordered]@{}
    $flags[''] = [IO.FileAttributes]::Archive
    $flags[$Fixture.Dirs[0]] = [IO.FileAttributes]::Hidden
    $flags[$Fixture.Dirs[1]] = [IO.FileAttributes]::System
    $flags['empty'] = [IO.FileAttributes]::Hidden -bor [IO.FileAttributes]::System
    $flags['filtered'] = [IO.FileAttributes]0
    foreach ($entry in $flags.GetEnumerator()) {
        $path = if ($entry.Key -eq '') { $Fixture.Root } else { Join-Path $Fixture.Root $entry.Key }
        $value = if ([int]$entry.Value -eq 0) { [IO.FileAttributes]::Normal } else { $entry.Value }
        [IO.File]::SetAttributes($path, $value)
        Assert-True (([IO.File]::GetAttributes($path) -band $mask) -eq $entry.Value) "Seed distinct directory flags: $($entry.Key)"
    }
    Test-RecursiveUnicodeFilterGui -Fixture $Fixture -Mode 'KeepEmpty' -Source $Source
    $copyRoot = Join-Path $Fixture.Target $Fixture.Name
    foreach ($entry in $flags.GetEnumerator()) {
        $original = if ($entry.Key -eq '') { $Fixture.Root } else { Join-Path $Fixture.Root $entry.Key }
        $copied = if ($entry.Key -eq '') { $copyRoot } else { Join-Path $copyRoot $entry.Key }
        Assert-True (([IO.File]::GetAttributes($original) -band $mask) -eq $entry.Value) "Source directory flags unchanged: $($entry.Key)"
        Assert-True (([IO.File]::GetAttributes($copied) -band $mask) -eq $entry.Value) "Copied exact directory flags: $($entry.Key)"
    }
}

# Independent native enumeration for the failing long-file ADS test.
# The FileSystem provider's Get-Item -Stream fails on this existing long path.
function Get-RecursiveIgnoreAdsStreamNames {
    param([string]$Path)
    if (-not ('RecursiveIgnoreAdsInventory' -as [type])) {
        Add-Type -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Runtime.InteropServices;

public static class RecursiveIgnoreAdsInventory
{
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    private struct StreamData
    {
        public long Size;
        [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 296)]
        public string Name;
    }

    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, ExactSpelling = true, SetLastError = true)]
    private static extern IntPtr FindFirstStreamW(string path, int infoLevel, out StreamData data, uint flags);

    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, ExactSpelling = true, SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool FindNextStreamW(IntPtr handle, out StreamData data);

    [DllImport("kernel32.dll", ExactSpelling = true, SetLastError = true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    private static extern bool FindClose(IntPtr handle);

    public static string[] Names(string path)
    {
        // The fixture uses an absolute local path; use the extended-length
        // Win32 spelling rather than any provider or ANSI conversion.
        if (path.Length < 3 || path[1] != ':' || path[2] != '\\')
            throw new ArgumentException("Expected an absolute local fixture path.");
        StreamData data;
        IntPtr handle = FindFirstStreamW(@"\\?\" + path, 0, out data, 0);
        if (handle == new IntPtr(-1))
            throw new Win32Exception(Marshal.GetLastWin32Error(), "FindFirstStreamW failed");
        try
        {
            var names = new List<string> { data.Name };
            while (FindNextStreamW(handle, out data))
                names.Add(data.Name);
            int error = Marshal.GetLastWin32Error();
            if (error != 38) // ERROR_HANDLE_EOF: normal end of enumeration
                throw new Win32Exception(error, "FindNextStreamW failed");
            return names.ToArray();
        }
        finally
        {
            if (!FindClose(handle))
                throw new Win32Exception(Marshal.GetLastWin32Error(), "FindClose failed");
        }
    }
}
'@
    }
    [RecursiveIgnoreAdsInventory]::Names($Path)
}

# Separate real-host F5 regression for the persisted Ignore ADS option.
function Test-RecursiveUnicodeIgnoreAdsGui {
    param([object]$Fixture, [string]$Source)
    $original = Join-Path $Fixture.Root $Fixture.Keep
    $stream = ':metadata_識別_😀'
    $empty = ':empty'
    $bytes = [byte[]]@(0, 0xFE, 0x17, 0x81)
    [IO.File]::WriteAllBytes($original + $stream, $bytes)
    [IO.File]::WriteAllBytes($original + $empty, [byte[]]::new(0))
    Assert-True ([Linq.Enumerable]::SequenceEqual[byte](
        [IO.File]::ReadAllBytes($original + $stream), $bytes)) 'Seed distinct populated ADS'
    Assert-True ([IO.File]::ReadAllBytes($original + $empty).Length -eq 0) 'Seed empty ADS'
    $before = @(Get-RecursiveIgnoreAdsStreamNames $original)
    Assert-True ($before.Count -eq 3) 'Source has exactly primary plus two named streams'
    Test-RecursiveUnicodeFilterGui -Fixture $Fixture -Mode 'KeepEmpty' -Source $Source
    $copied = Join-Path (Join-Path $Fixture.Target $Fixture.Name) $Fixture.Keep
    $after = @(Get-RecursiveIgnoreAdsStreamNames $copied)
    Assert-True ($after.Count -eq 1 -and $after[0] -eq '::$DATA') 'Recursive Ignore ADS leaves only primary stream'
    Assert-True ([Linq.Enumerable]::SequenceEqual[byte](
        [IO.File]::ReadAllBytes($original + $stream), $bytes)) 'Populated source ADS unchanged'
    Assert-True ([IO.File]::ReadAllBytes($original + $empty).Length -eq 0) 'Empty source ADS unchanged'
    Assert-True (@(Get-RecursiveIgnoreAdsStreamNames $original).Count -eq 3) 'Exact source stream count unchanged'
}

# Real-host counterpart to the directory stream and budget regression.
function Test-RecursiveUnicodeDirectoryStreamsGui {
    param([object]$Fixture, [string]$Source)
    $stream = ':directory_識別_😀'
    $empty = ':empty'
    $cases = @(
        @{ Relative = ''; Bytes = [byte[]]@(0, 0xFE, 1) }
        @{ Relative = $Fixture.Dirs[1]; Bytes = [byte[]]@(0x81, 0, 3, 5) }
        @{ Relative = 'empty'; Bytes = [byte[]]@(11, 12) }
    )
    foreach ($case in $cases) {
        $path = if ($case.Relative -eq '') { $Fixture.Root } else { Join-Path $Fixture.Root $case.Relative }
        [IO.File]::WriteAllBytes($path + $stream, $case.Bytes)
        [IO.File]::WriteAllBytes($path + $empty, [byte[]]::new(0))
        Assert-True ([Linq.Enumerable]::SequenceEqual[byte](
            [IO.File]::ReadAllBytes($path + $stream), $case.Bytes)) 'Seed distinct directory ADS'
        Assert-True ([IO.File]::ReadAllBytes($path + $empty).Length -eq 0) 'Seed empty directory ADS'
    }
    $originalFile = Join-Path $Fixture.Root $Fixture.Keep
    $fileStream = [byte[]]@(8, 0, 0xFF, 3)
    [IO.File]::WriteAllBytes($originalFile + $stream, $fileStream)
    Test-RecursiveUnicodeFilterGui -Fixture $Fixture -Mode 'KeepEmpty' -Source $Source
    $copyRoot = Join-Path $Fixture.Target $Fixture.Name
    foreach ($case in $cases) {
        foreach ($root in @($Fixture.Root, $copyRoot)) {
            $path = if ($case.Relative -eq '') { $root } else { Join-Path $root $case.Relative }
            Assert-True ([Linq.Enumerable]::SequenceEqual[byte](
                [IO.File]::ReadAllBytes($path + $stream), $case.Bytes)) "Exact directory ADS bytes: $path"
            Assert-True ([IO.File]::ReadAllBytes($path + $empty).Length -eq 0) "Empty directory ADS: $path"
            $named = @(Get-RecursiveIgnoreAdsStreamNames $path | Where-Object { $_ -ne '::$DATA' })
            Assert-True ($named.Count -eq 2) "Exact named directory stream count: $path"
        }
    }
    $copiedFile = Join-Path $copyRoot $Fixture.Keep
    foreach ($path in @($originalFile, $copiedFile)) {
        Assert-True ([Linq.Enumerable]::SequenceEqual[byte](
            [IO.File]::ReadAllBytes($path + $stream), $fileStream)) 'Regular file ADS retained'
        Assert-True (@(Get-RecursiveIgnoreAdsStreamNames $path).Count -eq 2) 'Exact file stream inventory'
    }
}

# Independent real-host check of ordinary read-only and indexing attributes.
function Test-RecursiveUnicodeReadOnlyIndexingGui {
    param([object]$Fixture, [string]$Source)
    $mask = [IO.FileAttributes]::ReadOnly -bor [IO.FileAttributes]::NotContentIndexed
    $flags = [ordered]@{}
    $flags[''] = $mask
    $flags[$Fixture.Dirs[0]] = [IO.FileAttributes]::NotContentIndexed
    $flags[$Fixture.Dirs[1]] = [IO.FileAttributes]::ReadOnly
    $flags['empty'] = [IO.FileAttributes]::ReadOnly
    $flags['filtered'] = [IO.FileAttributes]0
    $flags[$Fixture.Keep] = $mask
    $copyRoot = Join-Path $Fixture.Target $Fixture.Name
    try {
        foreach ($entry in $flags.GetEnumerator()) {
            $path = if ($entry.Key -eq '') { $Fixture.Root } else { Join-Path $Fixture.Root $entry.Key }
            $value = if ([int]$entry.Value -eq 0) { [IO.FileAttributes]::Normal } else { $entry.Value }
            [IO.File]::SetAttributes($path, $value)
            Assert-True (([IO.File]::GetAttributes($path) -band $mask) -eq $entry.Value) "Seed distinct read-only/indexing flags: $($entry.Key)"
        }
        Test-RecursiveUnicodeFilterGui -Fixture $Fixture -Mode 'KeepEmpty' -Source $Source
        foreach ($entry in $flags.GetEnumerator()) {
            foreach ($root in @($Fixture.Root, $copyRoot)) {
                $path = if ($entry.Key -eq '') { $root } else { Join-Path $root $entry.Key }
                Assert-True (([IO.File]::GetAttributes($path) -band $mask) -eq $entry.Value) "Exact read-only/indexing flags: $path"
            }
        }
    }
    finally {
        foreach ($root in @($Fixture.Root, $copyRoot)) {
            foreach ($relative in $flags.Keys) {
                $path = if ($relative -eq '') { $root } else { Join-Path $root $relative }
                if ([IO.File]::Exists($path) -or [IO.Directory]::Exists($path)) {
                    $remaining = [IO.File]::GetAttributes($path) -band (-bnot [int][IO.FileAttributes]::ReadOnly)
                    $value = if ([int]$remaining -eq 0) { [IO.FileAttributes]::Normal } else { [IO.FileAttributes]$remaining }
                    [IO.File]::SetAttributes($path, $value)
                }
            }
        }
    }
}


# Independent real-host race regression. No existing filter assertion changes.
function Open-RecursiveUnicodeRaceConfirmation {
    param([object]$Fixture)
    Focus-DirectoryRow -Name $Fixture.Name
    Assert-True ((Read-FocusedFullname) -ceq $Fixture.Root) 'Race fixture exact source identity'
    Send-Keys '{F5}'
    $observed = @{ Dialog = $null }
    Wait-Until {
        $observed.Dialog = Get-TestDialog
        -not [string]::IsNullOrEmpty($observed.Dialog)
    } 'Recursive F5 race confirmation'
    Assert-True ($observed.Dialog -match 'Copy this Unicode directory' -and
        $observed.Dialog.Contains($Fixture.Name) -and $observed.Dialog.Contains($Fixture.Target)) 'Exact source and target race confirmation'
}

function Test-RecursiveUnicodeTargetIdentityGui {
    param([object]$Fixture, [string]$Source)
    Send-Keys '{TAB}'
    Go-ToPath $Fixture.Target
    Assert-True ((Read-PanelPath) -ceq $Fixture.Target) 'Race fixture exact target panel'
    Send-Keys '{TAB}'
    Assert-True ((Read-PanelPath) -ceq $Source) 'Race fixture exact source panel'

    # A final name created after the modal confirmation must not be changed.
    Open-RecursiveUnicodeRaceConfirmation -Fixture $Fixture
    $occupied = Join-Path $Fixture.Target $Fixture.Name
    [void][IO.Directory]::CreateDirectory($occupied)
    [IO.File]::WriteAllBytes((Join-Path $occupied 'foreign.bin'), [byte[]]@(0x23, 0, 0xFE))
    Send-Keys '{ENTER}'
    Wait-Until { (Get-TestDialog) -match 'The directory identity or destination changed' } 'Late directory collision refused'
    Send-Keys '{ENTER}'
    Wait-Until { [string]::IsNullOrEmpty((Get-TestDialog)) } 'Collision warning dismissed'
    Assert-RecursiveFilterTree -Root $Fixture.Target -Files @{ ($Fixture.Name + '\foreign.bin') = [byte[]]@(0x23, 0, 0xFE) } -Directories @($Fixture.Name)
    Assert-RecursiveFilterTree -Root $Fixture.Root -Files $Fixture.Files -Directories $Fixture.Dirs
    [IO.File]::Delete((Join-Path $occupied 'foreign.bin'))
    [IO.Directory]::Delete($occupied)

    # Replace the actual target directory while the same path is displayed.
    # Both original and replacement remain live, ruling out file-ID reuse.
    $original = $Fixture.Target + '-original'
    [IO.File]::WriteAllBytes((Join-Path $Fixture.Target 'old-guard.bin'), [byte[]]@(1, 0, 0x81))
    Open-RecursiveUnicodeRaceConfirmation -Fixture $Fixture
    [IO.Directory]::Move($Fixture.Target, $original)
    [void][IO.Directory]::CreateDirectory($Fixture.Target)
    [IO.File]::WriteAllBytes((Join-Path $Fixture.Target 'new-guard.bin'), [byte[]]@(2, 0, 0x82))
    Send-Keys '{ENTER}'
    Wait-Until {
        (Get-TestDialog) -match 'Unicode directory copy failed \(Win32 1006\)|The directory identity or destination changed'
    } 'Replaced target directory refused'
    Send-Keys '{ENTER}'
    Wait-Until { [string]::IsNullOrEmpty((Get-TestDialog)) } 'Replacement warning dismissed'
    Assert-RecursiveFilterTree -Root $Fixture.Target -Files @{ 'new-guard.bin' = [byte[]]@(2, 0, 0x82) } -Directories @()
    Assert-RecursiveFilterTree -Root $original -Files @{ 'old-guard.bin' = [byte[]]@(1, 0, 0x81) } -Directories @()
    Assert-RecursiveFilterTree -Root $Fixture.Root -Files $Fixture.Files -Directories $Fixture.Dirs
    Assert-RecursiveFilterTree -Root $Fixture.EmptyRoot -Files @{ 'nested\ignored.bin' = [byte[]]@(11, 0, 12) } -Directories @('nested')
}

# Independent real-host regression for both saved Copy Attributes values.
function Test-RecursiveUnicodeFileAttributesGui {
    param([object]$Fixture, [string]$Source, [bool]$PreserveArchive)
    $original = Join-Path $Fixture.Root $Fixture.Keep
    $copied = Join-Path (Join-Path $Fixture.Target $Fixture.Name) $Fixture.Keep
    $flags = [IO.FileAttributes]::Hidden -bor [IO.FileAttributes]::System -bor [IO.FileAttributes]::ReadOnly -bor [IO.FileAttributes]::NotContentIndexed
    $mask = $flags -bor [IO.FileAttributes]::Archive
    try {
        [IO.File]::SetAttributes($original, $flags)
        Assert-True (([IO.File]::GetAttributes($original) -band $mask) -eq $flags) 'Seed exact source file flags without archive'
        Test-RecursiveUnicodeFilterGui -Fixture $Fixture -Mode 'KeepEmpty' -Source $Source
        $expected = if ($PreserveArchive) { $flags } else { $mask }
        Assert-True (([IO.File]::GetAttributes($copied) -band $mask) -eq $expected) 'Published file flags follow saved Copy Attributes'
        Assert-True (([IO.File]::GetAttributes($original) -band $mask) -eq $flags) 'Source file flags unchanged'
    }
    finally {
        foreach ($path in @($original,$copied)) {
            if ([IO.File]::Exists($path)) { [IO.File]::SetAttributes($path, [IO.FileAttributes]::Normal) }
        }
    }
}


# Independent FSCTL fixture preparation and actual saved Copy Attributes dispatch.
function Test-RecursiveUnicodeDirectoryCompressionGui {
    param([object]$Fixture, [string]$Source, [bool]$PreserveCompression)
    Add-Type -TypeDefinition @'
using System;
using System.ComponentModel;
using System.Runtime.InteropServices;
using Microsoft.Win32.SafeHandles;
public static class RecursiveCompressionFixture
{
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, ExactSpelling = true, SetLastError = true)]
    private static extern SafeFileHandle CreateFileW(string path, uint access, uint share,
        IntPtr security, uint creation, uint flags, IntPtr template);
    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern bool DeviceIoControl(SafeFileHandle file, uint control, ref ushort format,
        uint size, IntPtr output, uint outputSize, out uint returned, IntPtr overlapped);
    public static void Set(string path, bool compressed)
    {
        using (var file = CreateFileW(@"\\?\" + path, 0xC0000000, 7, IntPtr.Zero, 3,
            0x02000000, IntPtr.Zero))
        {
            if (file.IsInvalid) throw new Win32Exception(Marshal.GetLastWin32Error());
            ushort format = (ushort)(compressed ? 1 : 0);
            uint returned;
            if (!DeviceIoControl(file, 0x0009C040, ref format, 2, IntPtr.Zero, 0,
                out returned, IntPtr.Zero))
                throw new Win32Exception(Marshal.GetLastWin32Error());
        }
    }
}
'@
    $mask = [IO.FileAttributes]::Compressed
    $flags = [ordered]@{}
    $flags[''] = $true
    $flags[$Fixture.Dirs[0]] = $false
    $flags[$Fixture.Dirs[1]] = $true
    $flags['empty'] = $false
    $flags['filtered'] = $true
    [RecursiveCompressionFixture]::Set($Fixture.Target, $false)
    Assert-True (-not [IO.File]::GetAttributes($Fixture.Target).HasFlag($mask)) 'Uncompressed target parent verified'
    foreach ($entry in $flags.GetEnumerator()) {
        $path = if ($entry.Key -eq '') { $Fixture.Root } else { Join-Path $Fixture.Root $entry.Key }
        [RecursiveCompressionFixture]::Set($path, $entry.Value)
        Assert-True ([IO.File]::GetAttributes($path).HasFlag($mask) -eq $entry.Value) "Seed distinct directory compression: $($entry.Key)"
    }
    Test-RecursiveUnicodeFilterGui -Fixture $Fixture -Mode 'KeepEmpty' -Source $Source
    $copyRoot = Join-Path $Fixture.Target $Fixture.Name
    foreach ($entry in $flags.GetEnumerator()) {
        $original = if ($entry.Key -eq '') { $Fixture.Root } else { Join-Path $Fixture.Root $entry.Key }
        $copied = if ($entry.Key -eq '') { $copyRoot } else { Join-Path $copyRoot $entry.Key }
        Assert-True ([IO.File]::GetAttributes($original).HasFlag($mask) -eq $entry.Value) "Source compression unchanged: $($entry.Key)"
        Assert-True ([IO.File]::GetAttributes($copied).HasFlag($mask) -eq ($PreserveCompression -and $entry.Value)) "Exact copied directory compression: $($entry.Key)"
    }
}

# Separate real-host contract for regular-file compression, read-only and ADS.
function Test-RecursiveUnicodeFileCompressionGui {
    param([object]$Fixture, [string]$Source, [bool]$PreserveCompression)
    $mask = [IO.FileAttributes]::Compressed
    $ro = [IO.FileAttributes]::ReadOnly
    $plain = Join-Path (Split-Path $Fixture.Keep -Parent) 'plain-東京.txt'
    $Fixture.Files[$plain] = [byte[]]@(0x23, 0, 0xFE, 0x19)
    [IO.File]::WriteAllBytes((Join-Path $Fixture.Root $plain), $Fixture.Files[$plain])
    $copyRoot = Join-Path $Fixture.Target $Fixture.Name
    $stream = ':metadata_識別_😀'
    $cases = @(
        @{ Relative = $Fixture.Keep; Compressed = $true; Bytes = [byte[]]@(1,0,0xF9); Stamp = [DateTime]::new(2004,5,1,10,20,30,[DateTimeKind]::Utc) }
        @{ Relative = $plain; Compressed = $false; Bytes = [byte[]]@(2,0,0xF8); Stamp = [DateTime]::new(2005,6,2,11,21,31,[DateTimeKind]::Utc) }
    )
    Assert-True (-not [IO.File]::GetAttributes($Fixture.Target).HasFlag($mask)) 'Uncompressed target parent required'
    try {
        foreach ($case in $cases) {
            $path = Join-Path $Fixture.Root $case.Relative
            [IO.File]::WriteAllBytes($path + $stream, $case.Bytes)
            if ($case.Compressed) {
                $file = [IO.File]::Open($path, [IO.FileMode]::Open, [IO.FileAccess]::ReadWrite, [IO.FileShare]::Read)
                try { [SalamanderGuiNative]::CompressLegacyFindFixture($file) }
                finally { $file.Dispose() }
            }
            Assert-True ([IO.File]::GetAttributes($path).HasFlag($mask) -eq $case.Compressed) 'Seed exact source compression'
            [IO.File]::SetLastWriteTimeUtc($path, $case.Stamp)
            [IO.File]::SetAttributes($path, ([IO.File]::GetAttributes($path) -bor $ro))
            Assert-True ([IO.File]::GetAttributes($path).HasFlag($ro)) 'Seed read-only source'
        }
        Send-Keys '{TAB}'
        Go-ToPath $Fixture.Target
        Assert-True ((Read-PanelPath) -ceq $Fixture.Target) 'File compression target panel'
        Send-Keys '{TAB}'
        Assert-True ((Read-PanelPath) -ceq $Source) 'File compression source panel'
        $locked = [IO.File]::Open((Join-Path $Fixture.Root $Fixture.Locked), [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::None)
        try {
            Invoke-RecursiveFilterF5 -Name $Fixture.Name -SourceRoot $Fixture.Root -Target $Fixture.Target
            Wait-Until { [IO.File]::Exists((Join-Path $copyRoot $Fixture.Keep)) -and
                [IO.File]::Exists((Join-Path $copyRoot $plain)) -and
                [string]::IsNullOrEmpty((Get-TestDialog)) } 'Recursive file compression publication'
        }
        finally { $locked.Dispose() }
        $expected = [ordered]@{}
        $expected[$Fixture.Keep] = $Fixture.Files[$Fixture.Keep]
        $expected[$plain] = $Fixture.Files[$plain]
        Assert-RecursiveFilterTree -Root $copyRoot -Files $expected -Directories $Fixture.Dirs
        Assert-RecursiveFilterTree -Root $Fixture.Root -Files $Fixture.Files -Directories $Fixture.Dirs
        foreach ($case in $cases) {
            foreach ($root in @($Fixture.Root,$copyRoot)) {
                $path = Join-Path $root $case.Relative
                $compressed = $case.Compressed -and (($root -ceq $Fixture.Root) -or $PreserveCompression)
                $attr = [IO.File]::GetAttributes($path)
                Assert-True ($attr.HasFlag($mask) -eq $compressed) "Exact compression: $path"
                Assert-True ($attr.HasFlag($ro)) "Read-only preserved: $path"
                Assert-True ([IO.File]::GetLastWriteTimeUtc($path) -eq $case.Stamp) "Exact last-write: $path"
                Assert-True ([Linq.Enumerable]::SequenceEqual[byte](
                    [IO.File]::ReadAllBytes($path + $stream), $case.Bytes)) "Exact ADS bytes: $path"
                # The PowerShell FileSystem provider cannot enumerate streams on this long path.
                Assert-True (@(Get-RecursiveIgnoreAdsStreamNames $path).Count -eq 2) "Exact ADS count: $path"
            }
        }
        $roots = @([IO.Directory]::EnumerateFileSystemEntries($Fixture.Target))
        Assert-True ($roots.Count -eq 1 -and $roots[0] -ceq $copyRoot) 'No extra staging trees'
    }
    finally {
        foreach ($case in $cases) {
            foreach ($root in @($Fixture.Root,$copyRoot)) {
                $path = Join-Path $root $case.Relative
                if ([IO.File]::Exists($path)) {
                    $remaining = [IO.File]::GetAttributes($path) -band (-bnot [int]$ro)
                    [IO.File]::SetAttributes($path, $(if ([int]$remaining -eq 0) { [IO.FileAttributes]::Normal } else { [IO.FileAttributes]$remaining }))
                }
            }
        }
    }
}

# Independent real-host ACL fixtures and exact saved Copy Security options.
function Test-RecursiveUnicodeCopySecurityGui {
    param([object]$Fixture, [string]$Source, [bool]$PreserveSecurity)
    $sections = [Security.AccessControl.AccessControlSections]::Access -bor
        [Security.AccessControl.AccessControlSections]::Owner -bor
        [Security.AccessControl.AccessControlSections]::Group
    $identity = [Security.Principal.WindowsIdentity]::GetCurrent()
    try { $userSid = $identity.User } finally { $identity.Dispose() }
    $authenticated = [Security.Principal.SecurityIdentifier]::new('S-1-5-11')
    $everyone = [Security.Principal.SecurityIdentifier]::new('S-1-1-0')
    $system = [Security.Principal.SecurityIdentifier]::new('S-1-5-18')
    $allow = [Security.AccessControl.AccessControlType]::Allow
    function Read-FixtureAcl([string]$Path) {
        if ([IO.Directory]::Exists($Path)) {
            return [IO.FileSystemAclExtensions]::GetAccessControl([IO.DirectoryInfo]::new($Path), $sections)
        }
        [IO.FileSystemAclExtensions]::GetAccessControl([IO.FileInfo]::new($Path), $sections)
    }
    function Get-FixtureSignature([string]$Path) {
        $acl = Read-FixtureAcl $Path
        $rules = @($acl.GetAccessRules($true, $true, [Security.Principal.SecurityIdentifier]) |
            ForEach-Object {
                '{0}|{1}|{2}|{3}|{4}|{5}' -f $_.IdentityReference.Value, [int]$_.FileSystemRights,
                    [int]$_.AccessControlType, [int]$_.InheritanceFlags, [int]$_.PropagationFlags, $_.IsInherited
            } | Sort-Object)
        @($acl.GetOwner([Security.Principal.SecurityIdentifier]).Value,
          $acl.GetGroup([Security.Principal.SecurityIdentifier]).Value,
          [string]$acl.AreAccessRulesProtected, ($rules -join ';')) -join ':'
    }
    function Set-FixtureAcl([string]$Path, [Security.Principal.SecurityIdentifier]$Other) {
        $directory = [IO.Directory]::Exists($Path)
        $acl = if ($directory) { [Security.AccessControl.DirectorySecurity]::new() } else { [Security.AccessControl.FileSecurity]::new() }
        $inherit = if ($directory) {
            [Security.AccessControl.InheritanceFlags]::ContainerInherit -bor [Security.AccessControl.InheritanceFlags]::ObjectInherit
        } else { [Security.AccessControl.InheritanceFlags]::None }
        $acl.SetAccessRuleProtection($true, $false)
        $acl.AddAccessRule([Security.AccessControl.FileSystemAccessRule]::new(
            $userSid, [Security.AccessControl.FileSystemRights]::FullControl, $inherit,
            [Security.AccessControl.PropagationFlags]::None, $allow))
        $acl.AddAccessRule([Security.AccessControl.FileSystemAccessRule]::new(
            $Other, [Security.AccessControl.FileSystemRights]::Read, $inherit,
            [Security.AccessControl.PropagationFlags]::None, $allow))
        if ($directory) {
            [IO.FileSystemAclExtensions]::SetAccessControl([IO.DirectoryInfo]::new($Path), $acl)
        } else {
            [IO.FileSystemAclExtensions]::SetAccessControl([IO.FileInfo]::new($Path), $acl)
        }
        Assert-True ((Read-FixtureAcl $Path).AreAccessRulesProtected) "Protected fixture DACL: $Path"
        $actual = @((Read-FixtureAcl $Path).GetAccessRules($true, $false, [Security.Principal.SecurityIdentifier]) |
            Where-Object { $_.IdentityReference.Value -eq $Other.Value })
        Assert-True ($actual.Count -eq 1) "Distinct explicit fixture ACE: $Path"
    }
    Set-FixtureAcl $Fixture.Target $everyone
    Set-FixtureAcl $Fixture.Root $authenticated
    Set-FixtureAcl (Join-Path $Fixture.Root $Fixture.Dirs[1]) $system
    Set-FixtureAcl (Join-Path $Fixture.Root $Fixture.Keep) $authenticated
    $relative = @('') + $Fixture.Dirs + @($Fixture.Keep)
    $expected = [ordered]@{}
    foreach ($name in $relative) {
        $path = if ($name -eq '') { $Fixture.Root } else { Join-Path $Fixture.Root $name }
        $expected[$name] = Get-FixtureSignature $path
    }
    Assert-True (-not (Read-FixtureAcl (Join-Path $Fixture.Root $Fixture.Dirs[0])).AreAccessRulesProtected) 'Source child inherits security'
    Assert-True ($expected[''] -cne (Get-FixtureSignature $Fixture.Target)) 'Distinct source and destination parent ACLs'
    Test-RecursiveUnicodeFilterGui -Fixture $Fixture -Mode 'KeepEmpty' -Source $Source
    $copyRoot = Join-Path $Fixture.Target $Fixture.Name
    foreach ($name in $relative) {
        $original = if ($name -eq '') { $Fixture.Root } else { Join-Path $Fixture.Root $name }
        $copied = if ($name -eq '') { $copyRoot } else { Join-Path $copyRoot $name }
        Assert-True ((Get-FixtureSignature $original) -ceq $expected[$name]) "Source security unchanged: $name"
        if ($PreserveSecurity) {
            Assert-True ((Get-FixtureSignature $copied) -ceq $expected[$name]) "Exact owner/group/DACL including inheritance: $name"
        } else {
            $acl = Read-FixtureAcl $copied
            Assert-True (-not $acl.AreAccessRulesProtected) "Default destination inheritance: $name"
            $inherited = @($acl.GetAccessRules($false, $true, [Security.Principal.SecurityIdentifier]) |
                Where-Object { $_.IdentityReference.Value -eq $everyone.Value -and $_.IsInherited })
            Assert-True ($inherited.Count -ge 1) "Default destination inherits its parent ACE: $name"
        }
    }
}


# F5 must reject a destination parent inside the source even if a junction
# in an ancestor changes its spelling. Use an ordinary long descendant so
# the actual selected target directory itself is not a reparse point.
function Test-RecursiveUnicodeSelfCopyGui {
    param([object]$Fixture, [string]$Source)
    $aliasPath = Join-Path $Source ('self-copy-alias-' + [Guid]::NewGuid().ToString('N'))
    $relative = $Fixture.RetainedDirs[-1]
    $direct = Join-Path $Fixture.Root $relative
    $throughAlias = Join-Path $aliasPath $relative
    Assert-True ($direct.Length -gt 260 -and $throughAlias.Length -gt 260) 'Self-copy targets force the wide path'
    try {
        try {
            $null = New-Item -ItemType Junction -Path $aliasPath -Target $Fixture.Root -ErrorAction Stop
        }
        catch {
            Write-Host ('SKIP: could not create the required local junction fixture: ' + $_.Exception.Message)
            return
        }
        Assert-True (([IO.File]::GetAttributes($aliasPath) -band [IO.FileAttributes]::ReparsePoint) -ne 0) 'Real junction fixture'
        Assert-True (([IO.File]::GetAttributes($throughAlias) -band [IO.FileAttributes]::ReparsePoint) -eq 0) 'Alias target is an ordinary descendant'
        Assert-True ([Linq.Enumerable]::SequenceEqual[byte](
            [IO.File]::ReadAllBytes((Join-Path $aliasPath $Fixture.Keep)), $Fixture.Files[$Fixture.Keep])) 'Alias resolves to actual source payload'
        foreach ($target in @($direct, $throughAlias)) {
            Send-Keys '{TAB}'
            Go-ToPath $target
            Assert-True ((Read-PanelPath) -ceq $target) 'Exact self-copy target panel'
            Send-Keys '{TAB}'
            Assert-True ((Read-PanelPath) -ceq $Source) 'Exact self-copy source panel'
            Invoke-RecursiveFilterF5 -Name $Fixture.Name -SourceRoot $Fixture.Root -Target $target
            Wait-Until { (Get-TestDialog) -match 'Unicode directory copy failed \(Win32 87\)' } 'Self-copy refused before publication'
            Send-Keys '{ENTER}'
            Wait-Until { [string]::IsNullOrEmpty((Get-TestDialog)) } 'Self-copy warning dismissed'
            Assert-RecursiveFilterTree -Root $Fixture.Root -Files $Fixture.Files -Directories $Fixture.Dirs
        }
        Send-Keys '{TAB}'
        Go-ToPath $Fixture.Target
        Send-Keys '{TAB}'
        Assert-RecursiveFilterTree -Root $Fixture.Target -Files @{} -Directories @()
    }
    finally {
        if ([IO.Directory]::Exists($aliasPath)) { [IO.Directory]::Delete($aliasPath) }
    }
}

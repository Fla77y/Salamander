#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
[CmdletBinding()]
param([string]$PluginPath, [ValidateSet('Debug', 'Release')][string]$Configuration = 'Release')
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (-not $IsWindows -or -not [Environment]::Is64BitProcess) { throw 'ZIP listing verification requires 64-bit PowerShell 7 on Windows.' }

$repository = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..\..')).ProviderPath
$buildParent = Join-Path $repository '.Build'
$output = Join-Path $buildParent 'zip-wide-listing'
foreach ($directory in @($buildParent, $output)) {
    if ((Test-Path -LiteralPath $directory) -and
        (Get-Item -LiteralPath $directory -Force).Attributes.HasFlag([IO.FileAttributes]::ReparsePoint)) {
        throw "Refusing ZIP test output through a reparse point: $directory"
    }
}
[void][IO.Directory]::CreateDirectory($output)
if (-not $PluginPath) {
    . (Join-Path $PSScriptRoot '..\Package-Helpers.ps1')
    $msbuild = Join-Path (Get-VisualStudio2026) 'MSBuild\Current\Bin\amd64\MSBuild.exe'
    $project = Join-Path $repository 'src\plugins\zip\vcxproj\zip.vcxproj'
    $previousBuild = $env:OPENSAL_BUILD_DIR
    try {
        $env:OPENSAL_BUILD_DIR = $output + '\'
        $arguments = @($project, '/nologo', '/nr:false', '/m:1', '/t:Build', '/v:minimal',
            "/p:Platform=x64;Configuration=$Configuration", "/p:UserRootDir=$output\user-props\")
        & $msbuild @arguments | Out-Host
        if ($LASTEXITCODE -ne 0) { throw "ZIP $Configuration x64 build failed." }
    }
    finally { $env:OPENSAL_BUILD_DIR = $previousBuild }
    $PluginPath = Join-Path $output "salamander\${Configuration}_x64\plugins\zip\zip.spl"
}

Add-Type -TypeDefinition @"
using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Runtime.InteropServices;

public sealed class ZipUnicodeListingProbe : IDisposable
{
    [StructLayout(LayoutKind.Sequential, Pack = 4)]
    public struct Row
    {
        public uint Size, Index;
        public IntPtr Path;
        public ulong Unpacked, Packed;
        public uint LastWriteLow, LastWriteHigh, Attributes;
        public int Directory, Encrypted, Anti, PackedDefined, LastWriteDefined, AttributesDefined;
    }

    [StructLayout(LayoutKind.Sequential, Pack = 4)]
    private struct Table
    {
        public uint Size, Version;
        public IntPtr List;
    }

    [UnmanagedFunctionPointer(CallingConvention.Winapi)]
    private delegate int Query(uint version, uint capacity, out Table result);
    [UnmanagedFunctionPointer(CallingConvention.Winapi)]
    private delegate int Sink(IntPtr context, ref Row row);
    [UnmanagedFunctionPointer(CallingConvention.Winapi, CharSet = CharSet.Unicode, SetLastError = true)]
    private delegate int ListArchive(string path, Sink sink, IntPtr context);

    [DllImport("kernel32.dll", EntryPoint = "LoadLibraryExW", CharSet = CharSet.Unicode, SetLastError = true)]
    private static extern IntPtr LoadLibraryEx(string path, IntPtr file, uint flags);
    [DllImport("kernel32.dll", CharSet = CharSet.Ansi, ExactSpelling = true, SetLastError = true)]
    private static extern IntPtr GetProcAddress(IntPtr module, string name);
    [DllImport("kernel32.dll")]
    private static extern bool FreeLibrary(IntPtr module);

    private IntPtr module;
    private readonly ListArchive list;

    public sealed class Listing
    {
        public readonly List<Row> Rows = new List<Row>();
        public readonly List<string> Names = new List<string>();
        public bool Success;
        public int Error;
    }

    public ZipUnicodeListingProbe(string path)
    {
        module = LoadLibraryEx(path, IntPtr.Zero, 0x100 | 0x1000);
        if (module == IntPtr.Zero)
            throw new Win32Exception(Marshal.GetLastWin32Error(), "Cannot load the test-built ZIP module");
        try
        {
            IntPtr address = GetProcAddress(module, "SalamanderPluginQueryUnicodeArchiveListing");
            if (address == IntPtr.Zero)
                throw new EntryPointNotFoundException("ZIP Unicode archive listing export is missing");
            var query = Marshal.GetDelegateForFunctionPointer<Query>(address);
            uint bytes = (uint)Marshal.SizeOf<Table>();
            if (query(2, bytes, out _) != 0 || query(1, bytes - 1, out _) != 0 ||
                query(1, bytes, out var table) == 0 || table.Version != 1 || table.Size != bytes || table.List == IntPtr.Zero)
                throw new InvalidOperationException("ZIP Unicode archive listing negotiation is invalid");
            list = Marshal.GetDelegateForFunctionPointer<ListArchive>(table.List);
        }
        catch
        {
            Dispose();
            throw;
        }
    }

    public Listing Read(string path, bool cancel)
    {
        var result = new Listing();
        Sink sink = (IntPtr context, ref Row row) =>
        {
            if (row.Size != Marshal.SizeOf<Row>() || row.Path == IntPtr.Zero)
                return 0;
            result.Names.Add(Marshal.PtrToStringUni(row.Path));
            var copy = row;
            copy.Path = IntPtr.Zero;
            result.Rows.Add(copy);
            return cancel ? 0 : 1;
        };
        result.Success = list(path, sink, IntPtr.Zero) != 0;
        result.Error = Marshal.GetLastWin32Error();
        return result;
    }

    public void Dispose()
    {
        if (module != IntPtr.Zero)
        {
            FreeLibrary(module);
            module = IntPtr.Zero;
        }
    }
}
"@

function New-ZipUnicodeExtraFixture {
    param([string]$Path, [string]$UnicodeName)
    $zip = [IO.Compression.ZipFile]::Open($Path, [IO.Compression.ZipArchiveMode]::Create)
    try { [void]$zip.CreateEntry('123456789') }
    finally { $zip.Dispose() }

    # Add a well-formed Info-ZIP Unicode Path (0x7075) central extra.
    # "123456789" has the standard CRC-32 check value CBF43926.
    $archive = [IO.File]::ReadAllBytes($Path)
    $end = $archive.Length - 22
    $central = [BitConverter]::ToInt32($archive, $end + 16)
    $nameLength = [BitConverter]::ToUInt16($archive, $central + 28)
    if ([BitConverter]::ToUInt32($archive, $central) -ne 0x02014b50 -or $nameLength -ne 9 -or
        ([BitConverter]::ToUInt16($archive, $central + 8) -band 0x800) -or
        [BitConverter]::ToUInt16($archive, $central + 30) -ne 0) {
        throw 'Unexpected layout of the carrier ZIP.'
    }
    $utf8 = [Text.Encoding]::UTF8.GetBytes($UnicodeName)
    $extraHeader = [byte[]]@(0x75, 0x70, ($utf8.Length + 5), 0, 1, 0x26, 0x39, 0xF4, 0xCB)
    $extra = $extraHeader + $utf8
    $oldCentralSize = [BitConverter]::ToInt32($archive, $end + 12)
    [BitConverter]::GetBytes([uint16]$extra.Length).CopyTo($archive, $central + 30)
    [BitConverter]::GetBytes([uint32]($oldCentralSize + $extra.Length)).CopyTo($archive, $end + 12)
    $insert = $central + 46 + $nameLength
    $updated = [byte[]]::new($archive.Length + $extra.Length)
    [Array]::Copy($archive, 0, $updated, 0, $insert)
    $extra.CopyTo($updated, $insert)
    [Array]::Copy($archive, $insert, $updated, $insert + $extra.Length, $archive.Length - $insert)
    [IO.File]::WriteAllBytes($Path, $updated)
}

function Assert-ZipListingCountAndPrefix {
    param([ZipUnicodeListingProbe]$Module, [string]$Directory, [byte[]]$Original,
          [string[]]$ExpectedNames)

    $end = $Original.Length - 22
    if ([BitConverter]::ToUInt32($Original, $end) -ne 0x06054b50 -or
        [BitConverter]::ToUInt16($Original, $end + 8) -ne $ExpectedNames.Count -or
        [BitConverter]::ToUInt16($Original, $end + 10) -ne $ExpectedNames.Count) {
        throw 'Unexpected end record in the valid single-volume fixture.'
    }

    # Keep both count fields consistent with each other, but not with the
    # two actual central members. This isolates the completeness contract.
    foreach ($declared in [uint16[]]@(0, 1, 3)) {
        [byte[]]$candidate = $Original.Clone()
        $countBytes = [BitConverter]::GetBytes($declared)
        $countBytes.CopyTo($candidate, $end + 8)
        $countBytes.CopyTo($candidate, $end + 10)
        $badPath = Join-Path $Directory "mismatched-count-${declared}-東京.zip"
        [IO.File]::WriteAllBytes($badPath, $candidate)
        $bad = $Module.Read($badPath, $false)
        if ($bad.Success -or $bad.Error -ne 11) {
            throw "ZIP must reject a central count of $declared for two actual members (Win32 $($bad.Error))."
        }
        if (-not [Linq.Enumerable]::SequenceEqual[byte]($candidate, [IO.File]::ReadAllBytes($badPath))) {
            throw 'Rejected Unicode listing changed the source ZIP.'
        }
    }

    # A prefix does not change the stored central directory offsets or count.
    # The reader must still deliver every exact original name.
    $prefix = [Text.Encoding]::ASCII.GetBytes('archive with an unrelated data prefix')
    [byte[]]$prefixedBytes = $prefix + $Original
    $prefixed = Join-Path $Directory 'prefixed-大阪.zip'
    [IO.File]::WriteAllBytes($prefixed, $prefixedBytes)
    $actual = $Module.Read($prefixed, $false)
    if (-not $actual.Success -or $actual.Rows.Count -ne $ExpectedNames.Count) {
        throw "ZIP did not resolve a valid non-zero archive prefix (Win32 $($actual.Error))."
    }
    for ($index = 0; $index -lt $ExpectedNames.Count; $index++) {
        if (-not [string]::Equals($actual.Names[$index], $ExpectedNames[$index], [StringComparison]::Ordinal) -or
            $actual.Rows[$index].Index -ne $index) {
            throw "Prefixed ZIP changed the identity or index of member $index."
        }
    }
    if (-not [Linq.Enumerable]::SequenceEqual[byte]($prefixedBytes, [IO.File]::ReadAllBytes($prefixed))) {
        throw 'Unicode listing changed the prefixed ZIP.'
    }
}

$fixture = Join-Path $output ([Guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($fixture)
try {
    $module = [ZipUnicodeListingProbe]::new((Resolve-Path -LiteralPath $PluginPath).ProviderPath)
    try {
        $long = $fixture
        foreach ($index in 1..3) {
            $long = [IO.Directory]::CreateDirectory((Join-Path $long ('東京-' + $index + ('x' * 72)))).FullName
        }
        $archive = Join-Path $long 'archive-大阪-😀.zip'
        $directoryName = 'é-東京/'
        $memberName = $directoryName + '報告-😀.txt'
        $bytes = [Text.Encoding]::UTF8.GetBytes('exact payload')
        $zip = [IO.Compression.ZipFile]::Open($archive, [IO.Compression.ZipArchiveMode]::Create)
        try {
            [void]$zip.CreateEntry($directoryName)
            $stream = $zip.CreateEntry($memberName).Open()
            try { $stream.Write($bytes) }
            finally { $stream.Dispose() }
        }
        finally { $zip.Dispose() }

        $original = [IO.File]::ReadAllBytes($archive)
        $listed = $module.Read($archive, $false)
        if ($archive.Length -le 260 -or -not $listed.Success -or $listed.Names.Count -ne 2 -or
            -not [string]::Equals($listed.Names[0], $directoryName, [StringComparison]::Ordinal) -or
            -not [string]::Equals($listed.Names[1], $memberName, [StringComparison]::Ordinal) -or
            $listed.Rows[0].Index -ne 0 -or $listed.Rows[1].Index -ne 1 -or
            $listed.Rows[0].Directory -eq 0 -or $listed.Rows[1].Directory -ne 0 -or
            $listed.Rows[1].Unpacked -ne $bytes.Length -or $listed.Rows[1].PackedDefined -eq 0) {
            throw "ZIP must return every exact UTF-16 member and its metadata (Win32 $($listed.Error))."
        }

        $cancelled = $module.Read($archive, $true)
        if ($cancelled.Success -or $cancelled.Rows.Count -ne 1 -or $cancelled.Error -ne 1223) {
            throw 'ZIP must stop delivering rows immediately when its sink cancels.'
        }

        $empty = Join-Path $fixture 'empty.zip'
        [IO.Compression.ZipFile]::Open($empty, [IO.Compression.ZipArchiveMode]::Create).Dispose()
        $emptyListing = $module.Read($empty, $false)
        $missing = $module.Read((Join-Path $fixture 'missing.zip'), $false)
        if (-not $emptyListing.Success -or $emptyListing.Rows.Count -ne 0 -or
            $missing.Success -or $missing.Rows.Count -ne 0 -or $missing.Error -ne 2) {
            throw 'ZIP must distinguish a valid empty archive from a missing file.'
        }
        Assert-ZipListingCountAndPrefix -Module $module -Directory $long -Original $original -ExpectedNames @($directoryName, $memberName)

        $extraArchive = Join-Path $fixture 'unicode-extra.zip'
        New-ZipUnicodeExtraFixture -Path $extraArchive -UnicodeName $memberName
        $extraListing = $module.Read($extraArchive, $false)
        if (-not $extraListing.Success -or $extraListing.Names.Count -ne 1 -or
            -not [string]::Equals($extraListing.Names[0], $memberName, [StringComparison]::Ordinal)) {
            throw 'ZIP listing must use the exact CRC-verified Unicode Path extra.'
        }

        if (-not [Linq.Enumerable]::SequenceEqual[byte]([IO.File]::ReadAllBytes($archive), $original)) {
            throw 'ZIP listing changed the archive bytes.'
        }
    }
    finally { $module.Dispose() }
}
finally {
    $resolved = (Get-Item -LiteralPath $fixture -Force)
    if ($resolved.Parent.FullName -ne $output -or $resolved.Name -cnotmatch '^[0-9a-f]{32}$' -or
        $resolved.Attributes.HasFlag([IO.FileAttributes]::ReparsePoint)) {
        throw "Refusing ZIP test cleanup outside its own fixture: $fixture"
    }
    [IO.Directory]::Delete($resolved.FullName, $true)
}
Write-Host 'PASS: ZIP Unicode listing preserves exact long archive and member paths, metadata, cancellation and empty results.'

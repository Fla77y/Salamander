#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
[CmdletBinding()]
param([ValidateSet('Debug','Release')][string]$Configuration = 'Release')
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (-not $IsWindows -or -not [Environment]::Is64BitProcess) { throw 'ZIP probe requires Windows x64 PowerShell.' }
$repository = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..\..')).ProviderPath
. (Join-Path $PSScriptRoot '..\Package-Helpers.ps1')
$vs = Get-VisualStudio2026
$msbuild = Join-Path $vs 'MSBuild\Current\Bin\amd64\MSBuild.exe'
$vcvars = Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
$buildParent = Join-Path $repository '.Build'
$output = Join-Path $buildParent 'zip-wide-extraction-probe'
foreach ($directory in @($buildParent,$output)) {
    if ((Test-Path -LiteralPath $directory) -and
        (Get-Item -LiteralPath $directory -Force).Attributes.HasFlag([IO.FileAttributes]::ReparsePoint)) {
        throw "Refusing probe build via reparse point: $directory"
    }
}
[void][IO.Directory]::CreateDirectory($output)
$project = Join-Path $repository 'src\plugins\zip\vcxproj\zip.vcxproj'
$previousBuild = $env:OPENSAL_BUILD_DIR
try {
    $env:OPENSAL_BUILD_DIR = $output + '\'
    & $msbuild $project /nologo /nr:false /m:1 /t:Build /v:minimal "/p:Platform=x64;Configuration=$Configuration;OpenSalZipWideProbe=true" "/p:UserRootDir=$output\user-props\" | Out-Host
    if ($LASTEXITCODE -ne 0) { throw 'Instrumented ZIP SPL build failed.' }
}
finally { $env:OPENSAL_BUILD_DIR = $previousBuild }
$plugin = Join-Path $output "salamander\${Configuration}_x64\plugins\zip\zip.spl"
$fixture = Join-Path $output ([guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($fixture)
try {
    $zlib = Join-Path $repository 'src\common\dep\zlib'
    $crypt = Join-Path $repository 'src\common\dep\crypt'
    $source = Join-Path $PSScriptRoot 'Zip-WideExtractionProbe.cpp'
    $exe = Join-Path $fixture 'probe.exe'
    $cmd = Join-Path $fixture 'compile.cmd'
    $objects = @()
    $commands = @('@echo off', ('call "' + $vcvars + '" >nul'), 'if errorlevel 1 exit /b 1')
    foreach ($name in 'adler32','crc32','inflate','inffast','inftrees','zutil') {
        $object = Join-Path $fixture ($name + '.obj')
        $objects += '"' + $object + '"'
        $commands += ('cl /nologo /TC /c /W0 /D_CRT_SECURE_NO_WARNINGS /Fo:"' + $object + '" "' + (Join-Path $zlib ($name + '.c')) + '"')
        $commands += 'if errorlevel 1 exit /b 1'
    }
    foreach ($name in 'aescrypt','aeskey','aestab','fileenc','hmac','pwd2key','sha1') {
        $object = Join-Path $fixture ($name + '.obj')
        $objects += '"' + $object + '"'
        $commands += ('cl /nologo /TC /c /W0 /D_CRT_SECURE_NO_WARNINGS /Fo:"' + $object + '" "' + (Join-Path $crypt ($name + '.c')) + '"')
        $commands += 'if errorlevel 1 exit /b 1'
    }
    $commands += ('cl /nologo /W4 /WX /std:c++17 /EHsc /utf-8 /Fo:"' + (Join-Path $fixture 'probe.obj') + '" /Fe:"' + $exe + '" "' + $source + '" ' + ($objects -join ' '))
    $commands += 'exit /b %errorlevel%'
    $commands | Set-Content -LiteralPath $cmd -Encoding Ascii
    & cmd.exe /d /c $cmd
    if ($LASTEXITCODE -ne 0) { throw 'Native ZIP extraction probe build failed.' }
    $long = $fixture
    foreach ($i in 1..3) {
        $long = [IO.Directory]::CreateDirectory((Join-Path $long ('東京-' + $i + ('x' * 72)))).FullName
    }
    $archive = Join-Path $long 'archive-大阪-😀.zip'
    if ($archive.Length -le 260) { throw 'Long path prerequisite missing.' }
    & $exe $plugin $archive
    if ($LASTEXITCODE -ne 0) { throw "Native ZIP extraction probe failed ($LASTEXITCODE)." }
}
finally {
    $owned = Get-Item -LiteralPath $fixture -Force
    if ($owned.Parent.FullName -ne $output -or $owned.Name -cnotmatch '^[0-9a-f]{32}$' -or
        $owned.Attributes.HasFlag([IO.FileAttributes]::ReparsePoint)) { throw 'Refusing unowned fixture cleanup.' }
    [IO.Directory]::Delete($owned.FullName, $true)
}

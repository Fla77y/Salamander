#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (-not $IsWindows) { throw 'SalSpawn verification requires Windows and Visual Studio 2026.' }

function Invoke-SalSpawnProbe {
    param([string]$Executable, [string[]]$Arguments, [string]$WorkingDirectory)

    $start = [Diagnostics.ProcessStartInfo]::new($Executable)
    $start.UseShellExecute = $false
    $start.CreateNoWindow = $true
    $start.RedirectStandardOutput = $true
    $start.RedirectStandardError = $true
    $start.StandardOutputEncoding = [Text.Encoding]::UTF8
    $start.WorkingDirectory = $WorkingDirectory
    foreach ($argument in $Arguments) { $start.ArgumentList.Add($argument) }
    $process = [Diagnostics.Process]::Start($start)
    try {
        $stdout = $process.StandardOutput.ReadToEndAsync()
        $stderr = $process.StandardError.ReadToEndAsync()
        if (-not $process.WaitForExit(20000)) {
            $process.Kill($true)
            throw 'SalSpawn fixture process timed out.'
        }
        if (-not [Threading.Tasks.Task]::WaitAll(@($stdout, $stderr), 5000)) {
            throw 'SalSpawn fixture did not close its output streams.'
        }
        return @{ ExitCode = $process.ExitCode; Output = $stdout.Result; ErrorOutput = $stderr.Result }
    }
    finally { $process.Dispose() }
}

# Build the actual helper in a fresh directory, without invoking signing or deployment.
. (Join-Path $PSScriptRoot '..\Package-Helpers.ps1')
$repository = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..\..\..')).ProviderPath
$msbuild = Join-Path (Get-VisualStudio2026) 'MSBuild\Current\Bin\amd64\MSBuild.exe'
$project = Join-Path $repository 'src\vcxproj\salspawn\salspawn.vcxproj'
$buildParent = Join-Path $repository '.Build'
$root = Join-Path $buildParent ('salspawn-arguments-' + [guid]::NewGuid().ToString('N'))
if ((Test-Path -LiteralPath $buildParent) -and
    (Get-Item -LiteralPath $buildParent -Force).Attributes.HasFlag([IO.FileAttributes]::ReparsePoint)) {
    throw 'SalSpawn fixture may not use a redirected build directory.'
}
New-Item -ItemType Directory -Path $root | Out-Null
$completed = $false
try {
    $child = Join-Path $root 'external archiver probe.ps1'
    @'
[Console]::OutputEncoding = [Text.UTF8Encoding]::new($false)
[Console]::WriteLine((ConvertTo-Json -Compress -InputObject $args))
exit 37
'@ | Set-Content -LiteralPath $child -Encoding utf8
    $pwsh = Join-Path $PSHOME 'pwsh.exe'
    $expected = @('ASCII with spaces', '東京_😀_é', 'embedded "quote"', '', ('項' * 320))
    $command = @('-c10000', $pwsh, '-NoProfile', '-NonInteractive', '-File', $child) + $expected

    foreach ($configuration in @('Debug', 'Release')) {
        foreach ($platform in @('x64', 'Win32')) {
            $output = Join-Path $root "$configuration-$platform"
            $build = @($project, '/nologo', '/nr:false', '/m:1', '/t:Build', '/v:minimal',
                "/p:Configuration=$configuration;Platform=$platform;TreatWarningAsError=true",
                "/p:OutDir=$output\", "/p:IntDir=$output\obj\", "/p:UserRootDir=$root\user-props\",
                '/p:PostBuildEventUseInBuild=false')
            Invoke-Checked -Executable $msbuild -Arguments $build | Out-Host
            $spawn = Join-Path $output 'salspawn.exe'

            $help = Invoke-SalSpawnProbe -Executable $spawn -Arguments @('-?') -WorkingDirectory $root
            $lastHelpLine = "  c<num> - sets base of SALSPAWN error level to <num>`n`n"
            if ($help.ExitCode -ne 10001 -or -not $help.Output.EndsWith($lastHelpLine, [StringComparison]::Ordinal)) {
                throw "$configuration $platform SalSpawn help must print the complete error-base option and return 10001."
            }

            $result = Invoke-SalSpawnProbe -Executable $spawn -Arguments $command -WorkingDirectory $root
            if ($result.ExitCode -ne 37) {
                throw "$configuration $platform archiver exit code was $($result.ExitCode), expected 37. $($result.ErrorOutput)"
            }
            $actual = ConvertFrom-Json -InputObject $result.Output -NoEnumerate
            if ($actual.Count -ne $expected.Count) {
                throw "$configuration $platform changed the number of archiver arguments: $($result.Output)"
            }
            for ($index = 0; $index -lt $expected.Count; $index++) {
                if ($actual[$index] -cne $expected[$index]) {
                    throw "$configuration $platform changed archiver argument $index from [$($expected[$index])] to [$($actual[$index])]."
                }
            }

            $missing = Invoke-SalSpawnProbe -Executable $spawn -Arguments @(
                '-c10000', (Join-Path $root 'missing archiver.exe')) -WorkingDirectory $root
            if ($missing.ExitCode -ne 20002) {
                throw "$configuration $platform missing-archiver result was $($missing.ExitCode), expected 20002."
            }
            Write-Host "PASS: SalSpawn $configuration $platform prints complete help and preserves exact UTF-16 arguments and child/launch exit codes."
        }
    }
    $completed = $true
}
finally {
    if ($completed) {
        $fixture = Get-Item -LiteralPath $root -Force
        if ($fixture.FullName -cne $root -or $fixture.Attributes.HasFlag([IO.FileAttributes]::ReparsePoint) -or
            (Get-ChildItem -LiteralPath $root -Recurse -Force -Attributes ReparsePoint | Select-Object -First 1)) {
            throw 'Refusing to delete a redirected SalSpawn fixture.'
        }
        Remove-Item -LiteralPath $fixture.FullName -Recurse -Force
    }
    else { Write-Host "SalSpawn build and probe retained at $root" }
}

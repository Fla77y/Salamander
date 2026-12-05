#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
# Loaded by the manager before the two-pass test plan. No disk formatting,
# drive-letter changes, package installation or foreign file cleanup.
Set-StrictMode -Version Latest
. (Join-Path $PSScriptRoot 'Test-LocalTransferVolume.ps1')

function Read-TestSetupAnswer {
    param([Parameter(Mandatory)][string]$Question)
    if (-not [Environment]::UserInteractive -or [Console]::IsInputRedirected -or
        $env:CI -match '^(1|true)$') {
        throw "Nichtinteraktive Testumgebung: $Question Vorbedingungen explizit konfigurieren."
    }
    Read-Host $Question
}

function Confirm-TestSetup {
    param([Parameter(Mandatory)][string]$Question)
    (Read-TestSetupAnswer "$Question [j/N]") -match '^(j|ja|y|yes)$'
}

# Central resolve/validate/confirm/create/persist sequence. The injected
# operations let the contract test exercise it without touching the system.
function Resolve-TestEnvironmentSetting {
    param(
        [Parameter(Mandatory)][string]$Name,
        [Parameter(Mandatory)][scriptblock]$Validate,
        [Parameter(Mandatory)][scriptblock]$Configure,
        [Parameter(Mandatory)][string]$Question,
        [scriptblock]$ReadSetting = {
            param($key,$scope)
            [Environment]::GetEnvironmentVariable($key,$scope)
        },
        [scriptblock]$WriteSetting = {
            param($key,$value,$scope)
            [Environment]::SetEnvironmentVariable($key,$value,$scope)
        },
        [scriptblock]$Confirm = { param($message) Confirm-TestSetup $message }
    )
    $value = & $ReadSetting $Name 'Process'
    $fromUser = $false
    if ([string]::IsNullOrWhiteSpace($value)) {
        $value = & $ReadSetting $Name 'User'
        $fromUser = $true
    }
    if (-not [string]::IsNullOrWhiteSpace($value) -and (& $Validate $value)) {
        if ($fromUser) { & $WriteSetting $Name $value 'Process' }
        Write-Host "Voraussetzung OK: $Name"
        return $value
    }
    Write-Warning "Fehlende oder ungültige Testvoraussetzung: $Name"
    if (-not (& $Confirm $Question)) {
        throw "Testvorbereitung abgebrochen: $Name wurde nicht eingerichtet."
    }
    $value = & $Configure
    if ([string]::IsNullOrWhiteSpace($value) -or -not (& $Validate $value)) {
        throw "Testvorbereitung fehlgeschlagen: $Name ist nach Einrichtung ungültig."
    }
    # Never store an unvalidated value, or write machine-scope settings.
    & $WriteSetting $Name $value 'User'
    & $WriteSetting $Name $value 'Process'
    Write-Host "Voraussetzung eingerichtet und im Benutzerprofil gespeichert: $Name"
    return $value
}

function Import-TestEnvironmentSettings {
    foreach ($name in @('OPENSAL_CROSS_VOLUME_TEST_DIR','OPENSAL_RECURSIVE_TEST_DRIVE',
                        'OPENSAL_ADS_TEST_DRIVE','OPENSAL_EFS_TEST_FILE','OPENSAL_TEST_TRUST_PLUGIN_LOAD')) {
        if ([string]::IsNullOrWhiteSpace([Environment]::GetEnvironmentVariable($name,'Process'))) {
            $saved = [Environment]::GetEnvironmentVariable($name,'User')
            if (-not [string]::IsNullOrWhiteSpace($saved)) {
                [Environment]::SetEnvironmentVariable($name,$saved,'Process')
            }
        }
    }
}

function Test-PlainLocalTestPath {
    param([string]$Path, [switch]$File)
    try {
        if ($Path -notmatch '^[A-Za-z]:\\' -or -not [IO.Path]::IsPathFullyQualified($Path)) { return $false }
        $full = [IO.Path]::GetFullPath($Path)
        $item = Get-Item -LiteralPath $full -Force -ErrorAction Stop
        if (($File -and $item -isnot [IO.FileInfo]) -or
            (-not $File -and $item -isnot [IO.DirectoryInfo])) { return $false }
        if ($item.Attributes.HasFlag([IO.FileAttributes]::ReparsePoint)) { return $false }
        $parent = if ($File) { $item.Directory } else { $item.Parent }
        while ($null -ne $parent) {
            if (-not $parent.Exists -or $parent.Attributes.HasFlag([IO.FileAttributes]::ReparsePoint)) { return $false }
            $parent = $parent.Parent
        }
        return $true
    }
    catch { return $false }
}

function Get-TestVolumeCandidates {
    param([object[]]$Volumes,[string]$SourceId,[string[]]$FileSystems)
    foreach ($volume in $Volumes) {
        if ([string]$volume.DriveLetter -match '^[A-Za-z]$' -and
            -not [string]::IsNullOrWhiteSpace([string]$volume.UniqueId) -and
            $volume.UniqueId -ne $SourceId -and
            $volume.FileSystem -in $FileSystems -and
            $volume.DriveType -in @('Fixed','Removable') -and
            $volume.SizeRemaining -ge 32MB) { $volume }
    }
}

function Test-TestDrive {
    param([string]$Drive,[string]$SourceId,[string[]]$FileSystems)
    if ($Drive -notmatch '^[A-Za-z]$') { return $false }
    try {
        $volume = Get-LocalTransferTestVolume -Drive $Drive
        $valid = @(Get-TestVolumeCandidates -Volumes @($volume) -SourceId $SourceId -FileSystems $FileSystems)
        return ($valid.Count -eq 1 -and (Test-PlainLocalTestPath ($Drive + ':\')))
    }
    catch { return $false }
}

function Select-TestDrive {
    param([string]$SourceId,[string[]]$FileSystems)
    $volumes = @(foreach ($drive in [IO.DriveInfo]::GetDrives()) {
        if ($drive.IsReady -and [string]$drive.DriveType -in @('Fixed', 'Removable')) {
            try { Get-LocalTransferTestVolume -Drive $drive.Name.Substring(0,1) }
            catch { Write-Verbose $_.Exception.Message }
        }
    })
    $available = @(Get-TestVolumeCandidates -Volumes $volumes -SourceId $SourceId -FileSystems $FileSystems |
        Where-Object { Test-PlainLocalTestPath ([string]$_.DriveLetter + ':\') })
    if ($available.Count -eq 0) {
        throw "Kein geeignetes Zusatzvolume ($($FileSystems -join '/')) vorhanden. Ein eigenes Testvolume bereitstellen, dann erneut starten. Kein vorhandener Datenträger wird formatiert."
    }
    foreach ($volume in $available) {
        Write-Host ("  {0}: {1}, {2}, {3:N0} MiB frei" -f $volume.DriveLetter,$volume.FileSystem,$volume.FileSystemLabel,($volume.SizeRemaining / 1MB))
    }
    $drive = (Read-TestSetupAnswer 'Explizit freigegebenes Testlaufwerk (Buchstabe, leer = Abbruch)').Trim().ToUpperInvariant()
    if ($drive -notin @($available | ForEach-Object { [string]$_.DriveLetter })) {
        throw 'Kein angebotenes Testlaufwerk ausgewählt.'
    }
    return $drive
}

function New-TestOwnedDirectory {
    param([string]$Parent,[string]$Prefix)
    if (-not (Test-PlainLocalTestPath $Parent)) { throw "Unsicheres Testverzeichnis: $Parent" }
    $path = Join-Path $Parent ($Prefix + [guid]::NewGuid().ToString('N'))
    $null = New-Item -ItemType Directory -Path $path -ErrorAction Stop
    if (-not (Test-PlainLocalTestPath $path)) { throw "Testverzeichnis nicht sicher erstellt: $path" }
    return $path
}

function Test-NativeVolumeDirectory {
    param([string]$Path,[string]$SourceId)
    if ($Path.Length -ge 260 -or -not (Test-PlainLocalTestPath $Path)) { return $false }
    $full = [IO.Path]::GetFullPath($Path)
    if ($full.TrimEnd('\').Length -le 2) { return $false }
    return (Test-TestDrive -Drive $full.Substring(0,1) -SourceId $SourceId -FileSystems @('NTFS','exFAT','FAT32'))
}

function Test-EfsTestFixture {
    param([string]$Path)
    if (-not (Test-PlainLocalTestPath $Path -File)) { return $false }
    $full = [IO.Path]::GetFullPath($Path)
    if ($full.Length -ge 260 -or -not $full.StartsWith('C:\Test\',[StringComparison]::OrdinalIgnoreCase)) { return $false }
    $item = Get-Item -LiteralPath $full -Force -ErrorAction Stop
    if ($item.Name -cnotmatch '^[a-zA-Z0-9_-]+\.txt$' -or
        -not $item.Attributes.HasFlag([IO.FileAttributes]::Encrypted)) { return $false }
    try {
        $stream = [IO.File]::OpenRead($full)
        $stream.Dispose()
        return $true
    }
    catch { return $false }
}

function New-EfsTestFixture {
    $root = 'C:\Test'
    if (-not (Test-PlainLocalTestPath 'C:\')) { throw 'C: ist kein gewöhnliches lokales Volume.' }
    $volume = @(Get-Volume -DriveLetter C -ErrorAction Stop)
    if ($volume.Count -ne 1 -or $volume[0].FileSystem -ne 'NTFS') { throw 'EFS-Fixture benötigt NTFS auf C:.' }
    if (-not (Test-Path -LiteralPath $root)) { $null = New-Item -ItemType Directory -Path $root -ErrorAction Stop }
    $folder = New-TestOwnedDirectory -Parent $root -Prefix 'OpenSal-EFS-'
    $file = Join-Path $folder 'encrypted.txt'
    $stream = [IO.File]::Open($file,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try {
        $bytes = [Text.Encoding]::UTF8.GetBytes('Open Salamander EFS regression fixture')
        $stream.Write($bytes,0,$bytes.Length)
    }
    finally { $stream.Dispose() }
    # First EFS use can provision keys; the caller explicitly confirmed this.
    [IO.File]::Encrypt($file)
    if (-not (Test-EfsTestFixture $file)) { throw "EFS-Verschlüsselung nicht bestätigt: $file" }
    return $file
}

function Initialize-SalamanderTestEnvironment {
    param([Parameter(Mandatory)][System.Collections.Generic.HashSet[string]]$RequestedSet,
          [switch]$ExplicitPluginLoad)
    Import-TestEnvironmentSettings
    $full = $RequestedSet.Contains('--test-all')
    # Standard regression keeps the unconfigured native subcase optional.
    # A configured but missing directory is an environment error, not a SKIP.
    # Do not require administrative Get-Volume access or provision a volume
    # here; the native test still checks the actual volume and identity.
    if (-not $full -and $RequestedSet.Contains('--test')) {
        $nativeRoot = $env:OPENSAL_CROSS_VOLUME_TEST_DIR
        if (-not [string]::IsNullOrEmpty($nativeRoot) -and -not [IO.Directory]::Exists($nativeRoot)) {
            throw "OPENSAL_CROSS_VOLUME_TEST_DIR verweist auf kein erreichbares Verzeichnis: '$nativeRoot'. Testverzeichnis vor --test wiederherstellen oder mit ausdrücklicher Zustimmung neu einrichten."
        }
    }
    $recursive = $RequestedSet.Contains('--test-cross-volume-recursive-refusal') -or
                 $RequestedSet.Contains('--test-cross-volume-recursive-move')
    $ads = $RequestedSet.Contains('--test-cross-volume-ads')
    $efs = $RequestedSet.Contains('--test-legacy-find-efs')
    $load = $RequestedSet.Contains('--test-plugin-load')
    if (-not ($full -or $recursive -or $ads -or $efs -or $load)) { return }
    Write-Host '=== TESTUMGEBUNG: VORAUSSETZUNGEN ==='

    if ($full -or $recursive -or $ads) {
        $temp = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
        if (-not (Test-PlainLocalTestPath $temp)) { throw 'TEMP muss ein gewöhnliches lokales Verzeichnis sein.' }
        $source = Get-LocalTransferTestVolume -Drive $temp.Substring(0,1)
        if ($source.FileSystem -ne 'NTFS' -or $source.SizeRemaining -lt 32MB) {
            throw 'Die Cross-Volume-Matrix benötigt NTFS-TEMP mit eindeutigem Volume und mindestens 32 MiB frei.'
        }
        $sourceId = [string]$source.UniqueId
        $ntfsDrive = $null
        if ($full -or $recursive) {
            $setting = @{
                Name = 'OPENSAL_RECURSIVE_TEST_DRIVE'
                Question = 'Ein zusätzliches NTFS-Testvolume auswählen und dauerhaft für GUID-Testfixtures freigeben?'
                Validate = { param($v) Test-TestDrive -Drive $v -SourceId $sourceId -FileSystems @('NTFS') }
                Configure = { Select-TestDrive -SourceId $sourceId -FileSystems @('NTFS') }
            }
            $ntfsDrive = Resolve-TestEnvironmentSetting @setting
        }
        if ($full) {
            $setting = @{
                Name = 'OPENSAL_CROSS_VOLUME_TEST_DIR'
                Question = "Eigenes neues Testverzeichnis auf dem freigegebenen NTFS-Testvolume $ntfsDrive einrichten und speichern?"
                Validate = { param($v) Test-NativeVolumeDirectory -Path $v -SourceId $sourceId }
                Configure = { New-TestOwnedDirectory -Parent ($ntfsDrive + ':\') -Prefix 'OpenSal-Native-' }
            }
            $null = Resolve-TestEnvironmentSetting @setting
        }
        if ($full -or $ads) {
            $setting = @{
                Name = 'OPENSAL_ADS_TEST_DRIVE'
                Question = 'Ein zusätzliches exFAT/FAT32-Testvolume auswählen und dauerhaft für GUID-Testfixtures freigeben?'
                Validate = { param($v) Test-TestDrive -Drive $v -SourceId $sourceId -FileSystems @('exFAT','FAT32') }
                Configure = { Select-TestDrive -SourceId $sourceId -FileSystems @('exFAT','FAT32') }
            }
            $null = Resolve-TestEnvironmentSetting @setting
        }
    }
    if ($full -or $efs) {
        $setting = @{
            Name = 'OPENSAL_EFS_TEST_FILE'
            Question = 'Neue verschlüsselte Testdatei unter C:\Test erstellen und speichern? Erster EFS-Einsatz kann Benutzerschlüssel anlegen.'
            Validate = { param($v) Test-EfsTestFixture $v }
            Configure = { New-EfsTestFixture }
        }
        $null = Resolve-TestEnvironmentSetting @setting
    }
    if (($full -or $load) -and -not $ExplicitPluginLoad) {
        $setting = @{
            Name = 'OPENSAL_TEST_TRUST_PLUGIN_LOAD'
            Question = 'Alle installierten Salamander-Plugins sind vertrauenswürdig und dürfen dauerhaft im Test initialisiert werden?'
            Validate = { param($v) $v -ceq '1' }
            Configure = { '1' }
        }
        $null = Resolve-TestEnvironmentSetting @setting
    }
    Write-Host 'Testumgebung: alle angeforderten Environment-Voraussetzungen erfüllt.'
}

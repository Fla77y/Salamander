#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
[CmdletBinding()]
param(
    [ValidateSet('Debug','Release')][string]$Configuration = 'Release',
    [Parameter(Mandatory)][ValidateSet('History','Clipboard','RecycleFile','RecycleDirectory','PermanentDirectoryDelete','SavedUnicodeCopyFilter','SavedUnicodeRecursiveFilterKeepEmpty','SavedUnicodeRecursiveFilterSkipEmpty','SavedUnicodeRecursiveFilterPreserveTime','SavedUnicodeRecursiveFilterAttributes','SavedUnicodeRecursiveIgnoreAds','SavedUnicodeRecursiveDirectoryStreams','SavedUnicodeRecursiveReadOnlyIndexing','SavedUnicodeRecursiveTargetIdentity','SavedUnicodeRecursiveSelfCopy','SavedUnicodeRecursiveFileAttributesDefault','SavedUnicodeRecursiveFileAttributesPreserve','SavedUnicodeRecursiveDirectoryCompressionDefault','SavedUnicodeRecursiveDirectoryCompressionPreserve','SavedUnicodeRecursiveFileCompressionDefault','SavedUnicodeRecursiveFileCompressionPreserve','SavedUnicodeRecursiveSecurityDefault','SavedUnicodeRecursiveSecurityPreserve','SavedUnicodeIgnoreAds','SavedUnicodeCopySpeed','SavedUnicodeCopyAttributes','SavedUnicodeCopySecurity','SavedUnicodeStartOnIdle')][string]$Scenario
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
if (@(Get-Process salamand -ErrorAction SilentlyContinue).Count -ne 0) {
    throw 'Close all existing Salamander instances; this runner never kills them.'
}
$additionalDriverOptions = @()
$mode = switch ($Scenario) {
    History { '-LongNavigationHistoryOnly' }
    Clipboard { '-LongClipboardMoveOnly' }
    RecycleFile { '-LongRecycleOnly' }
    RecycleDirectory { '-LongRecycleDirectoryOnly' }
    PermanentDirectoryDelete { '-TemporaryDirectoryDeletionOnly' }
    SavedUnicodeRecursiveFilterKeepEmpty {
        $additionalDriverOptions = @('-SavedUnicodeRecursiveFilter','KeepEmpty')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeRecursiveFilterSkipEmpty {
        $additionalDriverOptions = @('-SavedUnicodeRecursiveFilter','SkipEmpty')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeRecursiveFilterPreserveTime {
        $additionalDriverOptions = @('-SavedUnicodeRecursiveFilter','PreserveTime')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeRecursiveFilterAttributes {
        $additionalDriverOptions = @('-SavedUnicodeRecursiveFilter','Attributes')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeRecursiveIgnoreAds {
        $additionalDriverOptions = @('-SavedUnicodeRecursiveFilter','IgnoreAds')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeRecursiveReadOnlyIndexing {
        $additionalDriverOptions = @('-SavedUnicodeRecursiveFilter','ReadOnlyIndexing')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeRecursiveDirectoryStreams {
        $additionalDriverOptions = @('-SavedUnicodeRecursiveFilter','DirectoryStreams')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeRecursiveFileAttributesDefault {
        $additionalDriverOptions = @('-SavedUnicodeRecursiveFilter','FileAttributesDefault')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeRecursiveFileAttributesPreserve {
        $additionalDriverOptions = @('-SavedUnicodeRecursiveFilter','FileAttributesPreserve')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeRecursiveDirectoryCompressionDefault {
        $additionalDriverOptions = @('-SavedUnicodeRecursiveFilter','DirectoryCompressionDefault')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeRecursiveDirectoryCompressionPreserve {
        $additionalDriverOptions = @('-SavedUnicodeRecursiveFilter','DirectoryCompressionPreserve')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeRecursiveFileCompressionDefault {
        $additionalDriverOptions = @('-SavedUnicodeRecursiveFilter','FileCompressionDefault')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeRecursiveFileCompressionPreserve {
        $additionalDriverOptions = @('-SavedUnicodeRecursiveFilter','FileCompressionPreserve')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeRecursiveSecurityDefault {
        $additionalDriverOptions = @('-SavedUnicodeRecursiveFilter','SecurityDefault')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeRecursiveSecurityPreserve {
        $additionalDriverOptions = @('-SavedUnicodeRecursiveFilter','SecurityPreserve')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeRecursiveTargetIdentity {
        $additionalDriverOptions = @('-SavedUnicodeRecursiveFilter','TargetIdentity')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeRecursiveSelfCopy {
        $additionalDriverOptions = @('-SavedUnicodeRecursiveFilter','SelfCopy')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeCopyFilter {
        $additionalDriverOptions = @('-SavedUnicodeCopyFilter')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeIgnoreAds {
        $additionalDriverOptions = @('-SavedUnicodeIgnoreAds')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeCopySpeed {
        $additionalDriverOptions = @('-SavedUnicodeCopySpeed')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeCopyAttributes {
        $additionalDriverOptions = @('-SavedUnicodeCopyAttributes')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeCopySecurity {
        $additionalDriverOptions = @('-SavedUnicodeCopySecurity')
        '-ShortUnicodeMultiSelectOnly'
    }
    SavedUnicodeStartOnIdle {
        $additionalDriverOptions = @('-SavedUnicodeStartOnIdle')
        '-ShortUnicodeMultiSelectOnly'
    }
}
$binary = & (Join-Path $PSScriptRoot 'Build-IsolatedGuiTest.ps1') -Configuration $Configuration -OutputName 'isolated-long-paths'
& pwsh -Sta -NoProfile -File (Join-Path $PSScriptRoot 'Test-SalamanderGui-LongPaths.ps1') -SalamanderExe $binary -IsolatedConfiguration $mode @additionalDriverOptions
if ($LASTEXITCODE -ne 0) { throw "Isolated long-path $Configuration $Scenario failed." }
if (@(Get-Process salamand -ErrorAction SilentlyContinue).Count -ne 0) {
    throw 'Salamander process still running after isolated long-path scenario.'
}

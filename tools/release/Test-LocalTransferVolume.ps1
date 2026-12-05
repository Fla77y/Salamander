#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later

# Storage CIM can deny queries from a standard user even when both explicitly
# configured volumes are accessible. Read the actual mount-manager identity.
function Get-LocalTransferTestVolume {
    param([Parameter(Mandatory)][ValidatePattern('^[A-Za-z]$')][string]$Drive)

    if (-not $IsWindows) { throw 'Cross-volume verification requires Windows.' }
    if (-not ('OpenSalamander.TestVolume' -as [type])) {
        Add-Type -TypeDefinition @'
using System;
using System.ComponentModel;
using System.Runtime.InteropServices;
using System.Text;

namespace OpenSalamander
{
    public static class TestVolume
    {
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode, ExactSpelling = true, SetLastError = true)]
        [return: MarshalAs(UnmanagedType.Bool)]
        private static extern bool GetVolumeNameForVolumeMountPointW(string root, StringBuilder name, uint size);

        public static string ReadName(string root)
        {
            var name = new StringBuilder(50);
            if (!GetVolumeNameForVolumeMountPointW(root, name, (uint)name.Capacity))
                throw new Win32Exception(Marshal.GetLastWin32Error());
            return name.ToString();
        }
    }
}
'@
    }
    $letter = $Drive.ToUpperInvariant()
    $root = '{0}:\' -f $letter
    $info = [IO.DriveInfo]::new($root)
    if (-not $info.IsReady -or [string]$info.DriveType -notin @('Fixed', 'Removable')) {
        throw "Transfer test drive $letter is not a ready local volume."
    }

    $identity = [OpenSalamander.TestVolume]::ReadName($root)
    $filesystem = $info.DriveFormat
    $label = $info.VolumeLabel
    $free = $info.AvailableFreeSpace
    if ($identity -notmatch '^\\\\\?\\Volume\{[0-9a-f-]{36}\}\\$' -or
        $identity -ine [OpenSalamander.TestVolume]::ReadName($root)) {
        throw "Cannot identify transfer test volume $letter unambiguously."
    }

    [pscustomobject]@{
        DriveLetter = $letter
        UniqueId = $identity
        FileSystem = $filesystem
        FileSystemLabel = $label
        DriveType = [string]$info.DriveType
        SizeRemaining = $free
    }
}

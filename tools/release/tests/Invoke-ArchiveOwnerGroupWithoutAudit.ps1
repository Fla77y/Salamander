#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
[CmdletBinding()]
param([Parameter(Mandatory)][string]$TestExe,
      [ValidateSet('All','Group','WithoutAudit')][string]$TestCase = 'All')

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$exe = (Resolve-Path -LiteralPath $TestExe).ProviderPath
$expectedExe = if ($TestCase -eq 'WithoutAudit') { 'archive_mutation_audit_sacl.exe' } else { 'archive_mutation_owner_group.exe' }
if (-not (Test-Path -LiteralPath $exe -PathType Leaf) -or
    [IO.Path]::GetFileName($exe) -ine $expectedExe) {
    throw "Expected the freshly compiled $expectedExe."
}

# Always run the privilege reduction in a separate process, even if this
# script is invoked directly in an interactive shell. Never change its token.
$worker = {
    param([string]$Exe, [string]$Case)
    Set-StrictMode -Version Latest
    $ErrorActionPreference = 'Stop'
    $PSNativeCommandUseErrorActionPreference = $false
    $whoami = Join-Path ([Environment]::SystemDirectory) 'whoami.exe'
    $before = @(& $whoami /priv)
    if ($LASTEXITCODE -ne 0) { throw 'Cannot inspect child token.' }
    if ($before -match '\bSeSecurityPrivilege\b') {
        Add-Type -TypeDefinition @'
using System;
using System.ComponentModel;
using System.Runtime.InteropServices;

public static class ArchiveAuditTestToken
{
    [StructLayout(LayoutKind.Sequential)]
    private struct TokenPrivileges
    {
        public uint Count;
        public uint LuidLow;
        public int LuidHigh;
        public uint Attributes;
    }

    [DllImport("advapi32.dll", SetLastError = true)]
    private static extern bool OpenProcessToken(
        IntPtr process, uint access, out IntPtr token);

    [DllImport("advapi32.dll", SetLastError = true, CharSet = CharSet.Unicode)]
    private static extern bool LookupPrivilegeValue(
        string system, string name, out long luid);

    [DllImport("advapi32.dll", SetLastError = true)]
    private static extern bool AdjustTokenPrivileges(
        IntPtr token, bool disableAll, ref TokenPrivileges state,
        uint length, IntPtr previous, IntPtr returned);

    [DllImport("kernel32.dll")]
    private static extern bool CloseHandle(IntPtr handle);

    public static void RemoveAuditPrivilege()
    {
        const uint TOKEN_QUERY = 0x0008;
        const uint TOKEN_ADJUST_PRIVILEGES = 0x0020;
        const uint SE_PRIVILEGE_REMOVED = 0x0004;
        IntPtr token;
        if (!OpenProcessToken(new IntPtr(-1), TOKEN_QUERY | TOKEN_ADJUST_PRIVILEGES, out token))
            throw new Win32Exception(Marshal.GetLastWin32Error());
        try
        {
            long luid;
            if (!LookupPrivilegeValue(null, "SeSecurityPrivilege", out luid))
                throw new Win32Exception(Marshal.GetLastWin32Error());
            var state = new TokenPrivileges {
                Count = 1,
                LuidLow = unchecked((uint)luid),
                LuidHigh = (int)(luid >> 32),
                Attributes = SE_PRIVILEGE_REMOVED
            };
            bool ok = AdjustTokenPrivileges(token, false, ref state, 0,
                IntPtr.Zero, IntPtr.Zero);
            int error = Marshal.GetLastWin32Error();
            if (!ok || error != 0)
                throw new Win32Exception(error);
        }
        finally { CloseHandle(token); }
    }
}
'@
        [ArchiveAuditTestToken]::RemoveAuditPrivilege()
    }

    $after = @(& $whoami /priv)
    if ($LASTEXITCODE -ne 0) { throw 'Cannot verify child token.' }
    $after | Write-Host
    if ($after -match '\bSeSecurityPrivilege\b') {
        throw 'Audit privilege still assigned in child token.'
    }
    # Compare all remaining privilege rows (including their status).
    $beforeRows = @($before | Where-Object { $_ -match '^\s*Se\S+Privilege\s' -and $_ -notmatch '\bSeSecurityPrivilege\b' })
    $afterRows = @($after | Where-Object { $_ -match '^\s*Se\S+Privilege\s' })
    if ($beforeRows.Count -eq 0 -or (($beforeRows | ForEach-Object { $_.Trim() -replace '\s+', ' ' }) -join "`n") -cne (($afterRows | ForEach-Object { $_.Trim() -replace '\s+', ' ' }) -join "`n")) {
        throw 'Other child token privileges changed or could not be verified.'
    }
    Write-Host 'PASS: child token has no SeSecurityPrivilege; other privilege rows unchanged.'
    switch ($Case) {
        All { & $Exe }
        Group { & $Exe '--group' }
        WithoutAudit { & $Exe '--without-audit' }
        default { throw 'Unknown archive test case.' }
    }
    exit $LASTEXITCODE
}

# Encode the command to preserve Unicode and quoting in the executable path.
$quotedExe = "'" + $exe.Replace("'", "''") + "'"
$command = "& {" + [Environment]::NewLine + $worker.ToString() +
    [Environment]::NewLine + "} " + $quotedExe + " '" + $TestCase + "'"
$encoded = [Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes($command))
& (Join-Path $PSHOME 'pwsh.exe') -NoLogo -NoProfile -EncodedCommand $encoded
exit $LASTEXITCODE

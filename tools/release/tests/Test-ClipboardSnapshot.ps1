#requires -Version 7.4
# Opt-in desktop regression. Saves every supported native clipboard format,
# exercises only test text/empty payloads, and restores the original in finally.
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if (-not $IsWindows -or [Threading.Thread]::CurrentThread.GetApartmentState() -ne 'STA') {
    throw 'Run this explicitly authorized desktop test using pwsh -Sta.'
}
Add-Type -AssemblyName System.Windows.Forms
Add-Type -Path (Join-Path $PSScriptRoot 'Clipboard-Snapshot.cs')
function Get-DibFingerprint {
    $data = [Windows.Forms.Clipboard]::GetDataObject()
    if ($null -eq $data) { return $null }
    $dib = $data.GetData([Windows.Forms.DataFormats]::Dib, $false)
    if ($dib -isnot [IO.MemoryStream]) { return $null }
    return [Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($dib.ToArray()))
}
$originalDibFingerprint = Get-DibFingerprint
$original = [SalamanderClipboardSnapshot]::Capture()
try {
    # Arrange
    $expected = 'Snapshot-äöü-東京-😀'
    [SalamanderClipboardSnapshot]::TraceState('before fixture SetText')
    [Windows.Forms.Clipboard]::SetText($expected)
    [SalamanderClipboardSnapshot]::TraceState('after fixture SetText')
    $text = [SalamanderClipboardSnapshot]::Capture()
    try {
        $text.TraceCapturedFixture($expected)
        [Windows.Forms.Clipboard]::SetText('replacement test payload')
        [SalamanderClipboardSnapshot]::TraceState('after replacement SetText')
        # Act
        $text.Restore()
        # Assert
        [SalamanderClipboardSnapshot]::TraceState('before WinForms GetText')
        $actual = [Windows.Forms.Clipboard]::GetText()
        [SalamanderClipboardSnapshot]::TraceState('after WinForms GetText')
        if ([SalamanderClipboardSnapshot]::DiagnosticsEnabled) {
            Write-Host ('[ClipboardTrace] managed fixture UTF-16 length={0}; expected={1}; ordinalMatch={2}' -f
                $actual.Length, $expected.Length, [string]::Equals($actual, $expected, [StringComparison]::Ordinal))
        }
        if ($actual -cne $expected) {
            try { [SalamanderClipboardSnapshot]::TraceLiveFixture($expected) }
            catch { Write-Host ('[ClipboardTrace] native failure probe unavailable: ' + $_.Exception.GetType().Name) }
            throw 'Native snapshot did not restore exact UTF-16 text.'
        }
    }
    finally { $text.Dispose() }
    Write-Host 'PASS: native clipboard snapshot restores exact UTF-16 text.'

    # Arrange
    [Windows.Forms.Clipboard]::Clear()
    $empty = [SalamanderClipboardSnapshot]::Capture()
    try {
        if ($empty.FormatCount -ne 0) { throw 'Empty clipboard fixture has formats.' }
        [Windows.Forms.Clipboard]::SetText('temporary test payload')
        # Act
        $empty.Restore()
        # Assert
        $check = [SalamanderClipboardSnapshot]::Capture()
        try {
            if ($check.FormatCount -ne 0) { throw 'Empty clipboard was not restored.' }
        }
        finally { $check.Dispose() }
    }
    finally { $empty.Dispose() }
    Write-Host 'PASS: native clipboard snapshot preserves the initially empty state.'
}
finally {
    try {
        $original.Restore()
        if ($null -ne $originalDibFingerprint -and
            (Get-DibFingerprint) -cne $originalDibFingerprint) {
            throw 'Original clipboard DIB bytes changed during restoration.'
        }
        Write-Host 'PASS: original native clipboard formats restored.'
    }
    finally { $original.Dispose() }
}

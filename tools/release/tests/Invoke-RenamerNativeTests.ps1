#requires -Version 7.4
# SPDX-FileCopyrightText: 2026 Open Salamander Authors
# SPDX-License-Identifier: GPL-2.0-or-later
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Vcvars64,
    [Parameter(Mandatory)][string]$BuildRoot,
    [Parameter(Mandatory)][ValidateSet('Debug','Release')][string]$Configuration,
    [ValidateSet('x64','Win32')][string]$Platform = 'x64'
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
if (-not $IsWindows) { throw 'Renamer native contracts require the Windows MSVC toolchain.' }
if (-not (Test-Path -LiteralPath $Vcvars64 -PathType Leaf)) { throw "MSVC toolchain missing: $Vcvars64" }
$repository = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..\..\..'))
$work = Join-Path ([IO.Path]::GetFullPath($BuildRoot)) ('tests\renamer-native-' + $Configuration + '-' + $Platform + '-' + [guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($work)

# Compile verbatim product definitions, not frozen copies or a second parser.
# These are intentionally isolated source-fragment contracts, NOT a link test
# of the complete product translation units or the installed plugin.
# Legacy source formatting is an explicit extraction prerequisite. Ambiguous
# or missing signatures/terminators fail the test rather than silently skipping.
function Get-ProductDefinition {
    param([string]$Relative,[string]$Signature,[string]$Terminator = '}')
    $source = [IO.File]::ReadAllText((Join-Path $repository $Relative)).Replace([string][char]13 + [char]10,[string][char]10)
    $signature = [regex]::Escape($Signature.Replace([string][char]13 + [char]10,[string][char]10))
    $pattern = '(?ms)^' + $signature + '[ \t]*\n\{.*?^' + [regex]::Escape($Terminator) + '[ \t]*(?=\n|\z)'
    $found = [regex]::Matches($source,$pattern)
    if ($found.Count -ne 1) { throw "Expected one exact product definition: $Relative / $Signature; found $($found.Count)." }
    $match = $found[0]
    $line = 1 + [regex]::Matches($source.Substring(0,$match.Index),'\n').Count
    return ('#line {0} "{1}"' -f $line,$Relative.Replace('\','/')) + [Environment]::NewLine + $match.Value
}

$utils = 'src/plugins/renamer/utils.cpp'
$rename = 'src/plugins/renamer/crenamer.cpp'
$header = 'src/plugins/renamer/crenamer.h'
$counter = 'src/plugins/renamer/crename2.cpp'
$nl = [string][char]10
$types = @(
    Get-ProductDefinition $header 'struct CSourceFile' '};'
    Get-ProductDefinition $header 'enum CChangeCase' '};'
    Get-ProductDefinition $header 'enum CRenameSpec' '};'
    Get-ProductDefinition $header 'enum CRenamerErrorType' '};'
    Get-ProductDefinition $header 'struct CExecuteNewNameParam' '};'
)
$definitions = @(
    Get-ProductDefinition $rename 'void CSourceFile::SetWideName(const WCHAR* name)'
    Get-ProductDefinition $rename 'static std::wstring SourceNameFromAnsi(const char* name)'
    Get-ProductDefinition $rename 'CSourceFile::CSourceFile(const WIN32_FIND_DATAW& data, const WCHAR* fullName)'
    Get-ProductDefinition $rename 'CSourceFile::CSourceFile(CSourceFile* orig)'
    Get-ProductDefinition $rename 'CSourceFile::CSourceFile(CSourceFile* orig, const char* newName)'
    Get-ProductDefinition $rename 'CSourceFile::~CSourceFile()'
    Get-ProductDefinition 'src/plugins/renamer/rendlg2.cpp' 'static void SwapCycleName(CSourceFile* file, CSourceFile* replacement)'
    Get-ProductDefinition $utils ('const char*' + $nl + 'StrQChr(const char* start, const char* end, char q, char c)')
    Get-ProductDefinition $utils 'BOOL IsValidInt(const char* begin, const char* end, BOOL isSigned)'
    Get-ProductDefinition $utils 'BOOL IsValidFloat(const char* begin, const char* end)'
    Get-ProductDefinition $utils 'char* StripRoot(char* path, int rootLen)'
    Get-ProductDefinition $utils 'int CutTrailingDots(char* name, int len, CRenameSpec spec)'
    Get-ProductDefinition $utils 'char* Replace(char* string, char s, char d)'
    Get-ProductDefinition 'src/plugins/renamer/rendlg4.cpp' 'BOOL EscapeQuotes(const char* string, char* escaped)'
    Get-ProductDefinition $rename ('void ChangeCase(CChangeCase change, char* dst, const char* src,' + $nl + '                const char* start, const char* end)')
    Get-ProductDefinition $rename 'BOOL SafeCopy(char* dest, int max, int& pos, const char* source, int count)'
    Get-ProductDefinition $rename ('BOOL SafeCopy(char* dest, int max, int& pos, const char* source, int count,' + $nl + '              CChangeCase changeCase)')
    Get-ProductDefinition $rename 'BOOL CRenamer::ValidetaReplacePattern()'
    Get-ProductDefinition $rename 'BOOL CRenamer::SafeSubst(char* dest, int max, int& pos)'
    Get-ProductDefinition 'src/plugins/renamer/renamer.cpp' 'int SalPrintf(char* buffer, unsigned count, const char* format, ...)'
    Get-ProductDefinition 'src/plugins/renamer/varstr.cpp' ('BOOL CVarString::CVariable::SetArguments(const char* argStart, const char* argEnd,' + $nl + '                                         int& error, const char*& errorPos1, const char*& errorPos2)')
    Get-ProductDefinition $counter 'class CVariableEx : public CVarString::CVariable' '};'
    Get-ProductDefinition $counter 'class CVarCounter : public CVariableEx' '};'
)
$generatedTypes = Join-Path $work 'renamer_native_types.inc'
[IO.File]::WriteAllText($generatedTypes,($types -join ($nl + $nl)) + $nl,[Text.UTF8Encoding]::new($false))
$generated = Join-Path $work 'renamer_native_product.inc'
[IO.File]::WriteAllText($generated,($definitions -join ($nl + $nl)) + $nl,[Text.UTF8Encoding]::new($false))
$unicodeDefinitions = @(
    Get-ProductDefinition $rename 'void CSourceFile::SetWideName(const WCHAR* name)'
    Get-ProductDefinition $rename 'static std::wstring SourceNameFromAnsi(const char* name)'
    Get-ProductDefinition $rename 'CSourceFile::CSourceFile(const WIN32_FIND_DATAW& data, const WCHAR* fullName)'
    Get-ProductDefinition $rename 'CSourceFile::~CSourceFile()'
    Get-ProductDefinition $rename 'void CRenamerOptions::Reset(BOOL soft)'
    Get-ProductDefinition $utils 'int ReadManualLineWide(HWND edit, int index, TBuffer<WCHAR>& result)'
    Get-ProductDefinition $utils 'BOOL CBuffer::Reserve(size_t size)'
    Get-ProductDefinition $utils 'int GetRegExpErrorID(CRegExpErrors err)'
    Get-ProductDefinition 'src/plugins/renamer/regexp.cpp' 'const char* RegExpErrorText(CRegExpErrors err)'
)
$wideSupport = 'src/plugins/renamer/wide_support.cpp'
$unicodeSupport = @(
    Get-ProductDefinition $wideSupport 'BOOL ProcessPath::Resolve(const WCHAR* path, BOOL directory)'
    Get-ProductDefinition $wideSupport 'BOOL DirectoryTraversal::Enter(const WCHAR* path)'
    Get-ProductDefinition $wideSupport 'BOOL TemporaryDirectory::Create(const WCHAR* parent)'
    Get-ProductDefinition $wideSupport 'void TemporaryDirectory::Reset() noexcept'
    Get-ProductDefinition $wideSupport 'BOOL EncodeText(const std::wstring& text, TextEncoding encoding, std::string& bytes)'
    Get-ProductDefinition $wideSupport 'BOOL DecodeText(const char* bytes, size_t length, TextEncoding encoding, std::wstring& text)'
    Get-ProductDefinition $wideSupport 'BOOL ReadManualBytes(HWND edit, BOOL forEditor, std::string& bytes, TextEncoding& encoding)'
    Get-ProductDefinition $wideSupport 'BOOL SetManualBytes(HWND edit, const char* bytes, size_t length, TextEncoding encoding, BOOL undo)'
    Get-ProductDefinition $wideSupport 'std::wstring FromAnsi(const char* text)'
    Get-ProductDefinition $wideSupport 'BOOL LoadString(HKEY key, const char* name, std::wstring& value, CSalamanderRegistryAbstract* registry)'
    Get-ProductDefinition $wideSupport 'BOOL SaveString(HKEY key, const char* name, const std::wstring& value, CSalamanderRegistryAbstract* registry)'
    Get-ProductDefinition $wideSupport 'BOOL ToLegacy(const std::wstring& value, char* buffer, size_t capacity)'
    Get-ProductDefinition $wideSupport 'int SalPrintf(WCHAR* buffer, unsigned capacity, const WCHAR* format, ...)'
    Get-ProductDefinition $wideSupport 'const WCHAR* StrQChr(const WCHAR* start, const WCHAR* end, WCHAR quote, WCHAR separator)'
    Get-ProductDefinition $wideSupport 'BOOL IsValidInt(const WCHAR* begin, const WCHAR* end, BOOL isSigned)'
    Get-ProductDefinition $wideSupport 'BOOL IsValidFloat(const WCHAR* begin, const WCHAR* end)'
    Get-ProductDefinition $wideSupport 'std::wstring ApiPath(const WCHAR* path)'
    Get-ProductDefinition $wideSupport 'BOOL Move(const WCHAR* source, const WCHAR* target, DWORD* error)'
    Get-ProductDefinition $wideSupport 'DWORD Attributes(const WCHAR* path)'
)
[IO.File]::WriteAllText((Join-Path $work 'renamer_unicode_product.inc'),
    ($unicodeDefinitions -join ($nl+$nl)) + $nl + 'namespace RenamerWide {' + $nl +
    ($unicodeSupport -join ($nl+$nl)) + $nl + '}' + $nl,[Text.UTF8Encoding]::new($false))
$manualIo = @(
    Get-ProductDefinition 'src/plugins/renamer/editor.cpp' 'static BOOL IgnoreMissingEditorEnvironment(const WCHAR* name)'
    Get-ProductDefinition 'src/plugins/renamer/editor.cpp' 'static std::wstring ShortEditorPath(const WCHAR* path)'
    Get-ProductDefinition 'src/plugins/renamer/editor.cpp' 'BOOL ExecuteEditor(const WCHAR* tempFile)'
    Get-ProductDefinition 'src/plugins/renamer/rendlg4.cpp' 'BOOL CRenamerDialog::ExportToTempFile()'
    Get-ProductDefinition 'src/plugins/renamer/rendlg4.cpp' 'BOOL CRenamerDialog::ImportFromTempFile()'
    Get-ProductDefinition 'src/plugins/renamer/rendlg4.cpp' 'BOOL CRenamerDialog::ExecuteCommand(const WCHAR* command)'
)
[IO.File]::WriteAllText((Join-Path $work 'renamer_manual_io_product.inc'),
    ($manualIo -join ($nl+$nl)) + $nl, [Text.UTF8Encoding]::new($false))
$test = Join-Path $repository 'tools\tests\renamer_native_contracts.cpp'
$shared = Join-Path $repository 'src\plugins\shared'
$flags = if ($Configuration -eq 'Debug') { '/MDd /Od /Zi /D_DEBUG' } else { '/MD /O2 /DNDEBUG' }
# Warning-as-error is deliberately not enabled for verbatim legacy fragments:
# the known discarded FALSE expression must reach the runtime RED assertions.
# No compiler errors or executable exit codes are suppressed.
$cmd = Join-Path $work 'compile.cmd'
@(
    '@echo off'
    'call "%~1" >nul'
    'if errorlevel 1 exit /b 1'
    ('cl.exe /nologo /W4 /std:c++17 /EHsc /utf-8 /D_CRT_SECURE_NO_WARNINGS ' + $flags +
        ' /I"' + $work + '" /I"' + $shared + '" /Fo"renamer_native_contracts.obj" /Fd"renamer_native_contracts.pdb" /Fe"renamer_native_contracts.exe" "' + $test + '" user32.lib')
    'exit /b %errorlevel%'
) | Set-Content -LiteralPath $cmd -Encoding Ascii
$unicodeCmd = Join-Path $work 'compile-unicode.cmd'
$plugin = Join-Path $repository 'src\plugins\renamer'
$unicodeTest = Join-Path $repository 'tools\tests\renamer_unicode_contracts.cpp'
# Reuse the independent, unchanged GUI rule corpus even when the desktop is
# unavailable. These native checks do not count as execution of GUI cases.
$hostCases = [IO.File]::ReadAllText((Join-Path $PSScriptRoot 'Renamer-HostCases.ps1'))
$caseFunction = [regex]::Match($hostCases, '(?ms)^function Get-RenamerCase \{.*?^\}')
if (-not $caseFunction.Success) { throw 'Renamer GUI rule corpus missing.' }
. ([scriptblock]::Create($caseFunction.Value))
function Convert-CppWideLiteral([string]$Value) {
    return 'L"' + $Value.Replace('\','\\').Replace('"','\"').Replace("`r",'\r').Replace("`n",'\n') + '"'
}
$ruleRows = @(
    foreach ($caseName in [regex]::Matches($caseFunction.Value, "(?m)^        '([^']+)' =")) {
        $RenamerHostCase = $caseName.Groups[1].Value
        $plan = Get-RenamerCase
        if ($plan.Manual) { continue }
        $counterIndex = 0
        foreach ($index in $plan.Preview) {
            $values = @($RenamerHostCase, $plan.Old[$index], $plan.NewName, $plan.Search, $plan.Replace,
                        $plan.New[$index]) | ForEach-Object { Convert-CppWideLiteral ([string]$_) }
            $ruleFlags = @([int]$plan.Sensitive,[int]$plan.Once,[int]$plan.Whole,[int]$plan.Regex,
                       [int]$plan.Exclude,[int]$plan.NameCase,[int]$plan.ExtCase,$counterIndex,[int]([string]::IsNullOrEmpty($plan.Error)))
            '{' + ($values -join ',') + ',' + ($ruleFlags -join ',') + '},'
            $counterIndex++
        }
    }
)
if ($ruleRows.Count -lt 100) { throw 'Incomplete independent GUI rule corpus.' }
[IO.File]::WriteAllText((Join-Path $work 'renamer_legacy_rules.inc'),
    ($ruleRows -join $nl), [Text.UTF8Encoding]::new($false))
@(
    '@echo off'
    'call "%~1" >nul'
    'if errorlevel 1 exit /b 1'
    ('cl.exe /nologo /W4 /Gy /J /std:c++17 /EHsc /utf-8 /DCALLSTK_DISABLE /D_CRT_SECURE_NO_WARNINGS /DWINVER=0x0601 /D_WIN32_WINNT=0x0601 ' + $flags +
        ' /I"' + $work + '" /I"' + $shared + '" /I"' + (Join-Path $shared 'lukas') + '" /I"' + $plugin +
        '" /Fd"renamer_unicode_contracts.pdb" /Fe"renamer_unicode_contracts.exe" "' + $unicodeTest +
        '" "' + (Join-Path $plugin 'wide_rules.cpp') + '" "' + (Join-Path $plugin 'wide_regex.cpp') +
        '" "' + (Join-Path $plugin 'wide_editor.cpp') +
        '" "' + (Join-Path $shared 'winliblt.cpp') + '" "' + (Join-Path $shared 'dbg.cpp') +
        '" user32.lib comctl32.lib gdi32.lib /link /OPT:REF')
    'exit /b %errorlevel%'
) | Set-Content -LiteralPath $unicodeCmd -Encoding Ascii

function Assert-NativeArchitecture([string]$Path) {
    $bytes = [IO.File]::ReadAllBytes($Path)
    if ($bytes.Length -lt 64) { throw 'Native regression has no PE header.' }
    $offset = [BitConverter]::ToInt32($bytes,60)
    $machine = if ($Platform -eq 'x64') { 0x8664 } else { 0x14c }
    if ($offset -lt 64 -or $offset -gt $bytes.Length - 6 -or
        [BitConverter]::ToUInt32($bytes,$offset) -ne 0x4550 -or
        [BitConverter]::ToUInt16($bytes,$offset+4) -ne $machine) { throw "Wrong native test architecture: $Platform" }
}
Write-Host "Renamer native source contracts: $Configuration $Platform, $($definitions.Count + $types.Count) exact current definitions."
Write-Host "Diagnostic build directory: $work"
Push-Location -LiteralPath $work
try {
    & cmd.exe /d /c compile.cmd $Vcvars64
    if ($LASTEXITCODE -ne 0) { throw "Renamer native compilation failed: $LASTEXITCODE" }
    Assert-NativeArchitecture (Join-Path $work 'renamer_native_contracts.exe')
    & (Join-Path $work 'renamer_native_contracts.exe')
    if ($LASTEXITCODE -ne 0) { throw "Renamer native contracts failed: $LASTEXITCODE" }
    & cmd.exe /d /c compile-unicode.cmd $Vcvars64
    if ($LASTEXITCODE -ne 0) { throw "Renamer linked UTF-16 compilation failed: $LASTEXITCODE" }
    Assert-NativeArchitecture (Join-Path $work 'renamer_unicode_contracts.exe')
    & (Join-Path $work 'renamer_unicode_contracts.exe') $work
    if ($LASTEXITCODE -ne 0) { throw "Renamer linked UTF-16 contracts failed: $LASTEXITCODE" }
    Write-Host "PASS: Renamer native $Configuration $Platform."
}
finally { Pop-Location }

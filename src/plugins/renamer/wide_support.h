// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "wide_regex.h"

namespace RenamerWide
{
extern thread_local const SalamanderSdk::UnicodeMenuServicesV2* HostServices;
std::wstring FromAnsi(const char* text);
BOOL LoadString(HKEY key, const char* name, std::wstring& value, CSalamanderRegistryAbstract* registry);
BOOL SaveString(HKEY key, const char* name, const std::wstring& value, CSalamanderRegistryAbstract* registry);
BOOL ToLegacy(const std::wstring& value, char* buffer, size_t capacity);
enum class TextEncoding { Legacy, Utf8, Utf16LE };
BOOL EncodeText(const std::wstring& text, TextEncoding encoding, std::string& bytes);
BOOL DecodeText(const char* bytes, size_t length, TextEncoding encoding, std::wstring& text);
BOOL ReadManualBytes(HWND edit, BOOL forEditor, std::string& bytes, TextEncoding& encoding);
BOOL SetManualBytes(HWND edit, const char* bytes, size_t length, TextEncoding encoding, BOOL undo);
void LoadHistory(HKEY key, const char* pattern, char** legacy, std::vector<std::wstring>& history,
                  CSalamanderRegistryAbstract* registry);
void SaveHistory(HKEY key, const char* pattern, const std::vector<std::wstring>& history,
                  CSalamanderRegistryAbstract* registry);
std::wstring ApiPath(const WCHAR* path);
BOOL CutDirectory(WCHAR* path);
BOOL PathAppend(WCHAR* path, const WCHAR* part, int capacity);
BOOL SameRoot(const WCHAR* a, const WCHAR* b);
DWORD Attributes(const WCHAR* path);
BOOL ClearReadOnly(const WCHAR* path);
BOOL Move(const WCHAR* source, const WCHAR* target, DWORD* error);
BOOL RemoveDir(const WCHAR* path);
int CompareNames(const WCHAR* a, size_t na, const WCHAR* b, size_t nb, BOOL ignoreCase);
inline int IdentityCompare(const WCHAR* a, const WCHAR* b)
{
    return CompareStringOrdinal(a, -1, b, -1, TRUE) - CSTR_EQUAL;
}
inline int IdentityComparePrefix(const WCHAR* a, const WCHAR* b, int units)
{
    return units ? CompareStringOrdinal(a, units, b, units, TRUE) - CSTR_EQUAL : 0;
}
inline const WCHAR* FileName(const WCHAR* path)
{
    const WCHAR* slash = wcsrchr(path, L'\\');
    return slash ? slash + 1 : path;
}
inline const WCHAR* GetNextPathComponent(const WCHAR* path)
{
    while (*path && *path != L'\\') ++path;
    return path;
}
struct CaseTable
{
    bool Upper;
    WCHAR operator[](WCHAR c) const
    {
        return Upper ? RenamerRegexW::UpperCharacter(c) : RenamerRegexW::LowerCharacter(c);
    }
};
constexpr CaseTable LowerCase{false}, UpperCase{true};
inline WCHAR ToLower(WCHAR c) { return LowerCase[c]; }
inline int IsAlnum(WCHAR c) { return RenamerRegexW::CharacterType(c) & (C1_ALPHA | C1_DIGIT); }
inline int IsDigit(WCHAR c) { return c >= L'0' && c <= L'9'; }
inline int CompareIEx(const WCHAR* a, int na, const WCHAR* b, int nb)
{
    return CompareStringOrdinal(a, na, b, nb, TRUE) - CSTR_EQUAL;
}

int SalPrintf(WCHAR* buffer, unsigned capacity, const WCHAR* format, ...);
const WCHAR* StrQChr(const WCHAR* start, const WCHAR* end, WCHAR quote, WCHAR separator);
BOOL IsValidInt(const WCHAR* begin, const WCHAR* end, BOOL isSigned);
BOOL IsValidFloat(const WCHAR* begin, const WCHAR* end);
inline WCHAR* StripRoot(WCHAR* path, int rootLen)
{
    WCHAR* relative = path + rootLen;
    return rootLen && *relative == L'\\' ? relative + 1 : relative;
}
inline const WCHAR* StripRoot(const WCHAR* path, int rootLen)
{
    return StripRoot(const_cast<WCHAR*>(path), rootLen);
}
}

BOOL FileError(HWND parent, const WCHAR* fileName, int error,
               BOOL retry, BOOL* skip, BOOL* skipAll, int title);
BOOL FileOverwrite(HWND parent, const WCHAR* target, const WCHAR* targetData,
                   const WCHAR* source, const WCHAR* sourceData, DWORD attr,
                   int question, int title, BOOL* skip, DWORD* silent);
BOOL ValidateFileName(const WCHAR* name, int length, CRenameSpec spec, BOOL* skip, BOOL* skipAll);
int CutTrailingDots(WCHAR* name, int length, CRenameSpec spec);

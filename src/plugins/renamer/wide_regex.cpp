// SPDX-License-Identifier: GPL-2.0-or-later
#include "precomp.h"
#include <process.h>
#include "wide_regex.h"

namespace RenamerRegexW
{
namespace
{
struct CharacterTables
{
    WCHAR Lower[65536];
    WCHAR Upper[65536];
    WORD Type[65536];
    CharacterTables()
    {
        for (unsigned i = 0; i < 65536; ++i)
            Lower[i] = Upper[i] = static_cast<WCHAR>(i);
        GetStringTypeW(CT_CTYPE1, Lower, 65536, Type);
        CharLowerBuffW(Lower, 65536);
        CharUpperBuffW(Upper, 65536);
    }
};
const CharacterTables& Tables()
{
    static const CharacterTables tables;
    return tables;
}
struct CaseTable
{
    bool Upper;
    WCHAR operator[](WCHAR c) const { return Upper ? Tables().Upper[c] : Tables().Lower[c]; }
};
struct TypeTable
{
    WORD operator[](WCHAR c) const { return Tables().Type[c]; }
};
const CaseTable LowerCase{false};
const TypeTable CType{};
int IsAlpha(WCHAR c) { return CType[c] & C1_ALPHA; }
int IsDigit(WCHAR c) { return c >= L'0' && c <= L'9'; }
int IsXdigit(WCHAR c) { return IsDigit(c) || (LowerCase[c] >= L'a' && LowerCase[c] <= L'f'); }
int IsWord(WCHAR c) { return (CType[c] & (C1_ALPHA | C1_DIGIT)) || c == L'_'; }
int InvertCase(WCHAR c) { return CType[c] & C1_UPPER ? Tables().Lower[c] : Tables().Upper[c]; }
size_t strlen(const WCHAR* text) { return wcslen(text); }
WCHAR* strchr(WCHAR* text, WCHAR c) { return wcschr(text, c); }
size_t strcspn(const WCHAR* text, const WCHAR* delimiters) { return wcscspn(text, delimiters); }
int strncmp(const WCHAR* a, const WCHAR* b, size_t n) { return wcsncmp(a, b, n); }
void memset(WCHAR* text, int value, size_t units) { wmemset(text, static_cast<WCHAR>(value), units); }
WCHAR* memchr(WCHAR* text, WCHAR c, size_t n) { return wmemchr(text, c, n); }
int memcmp(const WCHAR* a, const WCHAR* b, size_t n) { return wmemcmp(a, b, n); }
int MemCmpI(const WCHAR* a, const WCHAR* b, int n)
{
    for (int i = 0; i < n; ++i)
        if (LowerCase[a[i]] != LowerCase[b[i]])
            return LowerCase[a[i]] < LowerCase[b[i]] ? -1 : 1;
    return 0;
}
WCHAR* MemChrI(WCHAR* text, WCHAR c, int n)
{
    for (int i = 0; i < n; ++i)
        if (LowerCase[text[i]] == LowerCase[c])
            return text + i;
    return NULL;
}
}

// Deliberately scoped source instantiation: the grammar and matcher have one
// maintained implementation. All system headers are included above, before
// selecting its character type. No macro escapes this translation unit.
#define RENAMER_WIDE_REGEX
#define char WCHAR
#include "regexp.cpp"
#undef char
#undef RENAMER_WIDE_REGEX

WCHAR LowerCharacter(WCHAR c) { return Tables().Lower[c]; }
WCHAR UpperCharacter(WCHAR c) { return Tables().Upper[c]; }
WORD CharacterType(WCHAR c) { return Tables().Type[c]; }
}

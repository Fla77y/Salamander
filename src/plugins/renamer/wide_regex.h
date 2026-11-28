// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

// Private UTF-16 instantiation of the existing Renamer regex engine. It has
// the same grammar, capture numbering and error codes; no SDK vtable changes.
namespace RenamerRegexW
{
class CRegExpAbstract
{
public:
    int SubExpCount;
    WCHAR** Startp;
    WCHAR** Endp;
    virtual BOOL RegComp(WCHAR* expression, unsigned options) = 0;
    virtual BOOL RegExec(WCHAR* text, int length, int offset, BOOL separateThread = FALSE) = 0;
    virtual BOOL IsGood() = 0;
    virtual CRegExpErrors GetState() = 0;
    virtual const RegExpDiagnosticChar* GetStateText() = 0;
    virtual ~CRegExpAbstract() {}
};
CRegExpAbstract* CreateRegExp();
void ReleaseRegExp(CRegExpAbstract* expression);
WCHAR LowerCharacter(WCHAR c);
WCHAR UpperCharacter(WCHAR c);
WORD CharacterType(WCHAR c);
}

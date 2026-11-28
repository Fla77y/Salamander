// SPDX-License-Identifier: GPL-2.0-or-later
// UTF-16 port of the original variable and replacement grammar.
#pragma once
#include "wide_regex.h"
namespace RenamerWide
{
// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later



class CVarString
{
public:
    // classes
    class CVariable
    {
    public:
        static CVariable* Alloc() { return NULL; };
        virtual ~CVariable() { ; }

        virtual BOOL SetArguments(const WCHAR* argStart, const WCHAR* argEnd,
                                  int& error, const WCHAR*& errorPos1, const WCHAR*& errorPos2);
        virtual int Expand(WCHAR*& string, WCHAR* end, LPVOID param) = 0;
    };

    struct CVariableEntry
    {
        const WCHAR* Name;
        CVariable* (*Alloc)();
    };

    // methods
    CVarString();

    BOOL IsGood() { return Error == 0; }
    int GetError() { return Error; }

    BOOL Compile(const WCHAR* varText, int& error, int& errorPos1, int& errorPos2,
                 CVariableEntry* variables);

    int Execute(WCHAR* buffer, int max, LPVOID param);

protected:
    TIndirectArray<CVariable> Stack;
    TBuffer<WCHAR> Temp;
    int Error;
};
struct CExecuteNewNameParam
{
    CRenameSpec Spec;
    const CSourceFile* File;
    int Counter;
    int RootLen;
};

extern CVarString::CVariableEntry NewNameVariables[];

enum CRenamerErrorType
{
    retGenericError,
    retNewName,
    retBMSearch,
    retRegExp,
    retReplacePattern
};

// ****************************************************************************

class CRenamer
{
protected:
    std::wstring& Root;
    int& RootLen;

    // information about the last error
    int Error, ErrorPos1, ErrorPos2;
    CRenamerErrorType ErrorType;

    CRenameSpec Spec;
    CVarString NewName;
    CChangeCase FileCase;
    CChangeCase ExtCase;
    BOOL IncludePath;

    BOOL Substitute;
    std::wstring SearchText;
    BOOL CaseSensitive;
    RenamerRegexW::CRegExpAbstract* RegExp;
    WCHAR ReplaceWith[32768];
    int ReplaceWithLen;
    BOOL UseRegExp;
    BOOL WholeWords;
    BOOL Global;
    BOOL ExcludeExt;

public:
    CRenamer(std::wstring& root, int& rootLen);
    ~CRenamer();

    BOOL IsGood() { return Error == 0; }
    void GetError(int& error, int& errorPos1, int& errorPos2,
                  CRenamerErrorType& errorType)
    {
        error = Error;
        errorPos1 = ErrorPos1;
        errorPos2 = ErrorPos2;
        errorType = ErrorType;
    }

    BOOL SetOptions(CRenamerOptions* options);

    int Rename(CSourceFile* file, int counter, WCHAR* newName,
               WCHAR** newPart);

protected:
    int BMSearchForward(const WCHAR* string, int length, int offset);
    int BMSubst(const WCHAR* source, int len, WCHAR* dest, int max);
    BOOL ValidetaReplacePattern(); // must be called before SafeSubst, but only after RegCompile
    int SafeSubst(WCHAR* dest, int max, int& pos);
    int RESubst(const WCHAR* source, int len, WCHAR* dest, int max);
};

void ChangeCase(CChangeCase change, WCHAR* dst, const WCHAR* src,
                const WCHAR* start, const WCHAR* end);

}

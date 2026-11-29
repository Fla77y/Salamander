// SPDX-License-Identifier: GPL-2.0-or-later
// Port of varstr.cpp, crename2.cpp and crenamer.cpp. Grammar and diagnostics
// are retained; lengths and buffer capacities below count UTF-16 units.
#include "precomp.h"
#include "wide_support.h"
#include "wide_rules.h"
namespace RenamerWide
{
// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later



BOOL CVarString::CVariable::SetArguments(const WCHAR* argStart, const WCHAR* argEnd,
                                         int& error, const WCHAR*& errorPos1, const WCHAR*& errorPos2)
{
    
    if (argStart != argEnd)
    {
        error = IDS_EXP_UNEXPECTARG;
        errorPos1 = argStart;
        errorPos2 = argEnd;
        return FALSE;
    }
    return TRUE;
}

class CPlainText : public CVarString::CVariable
{
    WCHAR* Text;
    int Length;

public:
    CPlainText(const WCHAR* start, const WCHAR* end)
    {
        Length = (int)(end - start);
        Text = new WCHAR[Length];
        wmemcpy(Text, start, Length);
    }

    virtual ~CPlainText()
    {
        if (Text)
            delete[] Text;
    }

    virtual int Expand(WCHAR*& string, WCHAR* end, LPVOID param)
    {
        if (end - string < Length)
            return -1;
        wmemcpy(string, Text, Length);
        string += Length;
        return Length;
    }
};

// ****************************************************************************
//
// CVarString
//

CVarString::CVarString() : Stack(8, 8)
{
    ;
}

BOOL CVarString::Compile(const WCHAR* varText, int& error, int& errorPos1,
                         int& errorPos2, CVariableEntry* variables)
{
    
    Stack.DestroyMembers();
    Stack.ResetState();
    if (!Temp.Reserve(wcslen(varText) + 1))
    {
        Error = error = IDS_LOWMEM;
        errorPos1 = errorPos2 = 0;
        return FALSE;
    }
    const auto append = [this](CVariable* value)
    {
        if (Stack.Add(value) >= 0) return true;
        delete value;
        Stack.ResetState();
        return false;
    };
    WCHAR* tmp = Temp.Get();
    const WCHAR* src = varText;

    while (*src != 0)
    {
        if (*src == L'$')
        {
            if (*++src == 0)
            {
                // $ at the end of the string
                Error = error = IDS_EXP_TRAILINGDOLLAR;
                errorPos2 = errorPos1 = (int)(src - varText);
                return FALSE;
            }

            // check for the $$ escape sequence
            if (*src != L'$')
            {
                if (*src != L'(')
                {
                    // unexpected character; only $$ or $( are allowed
                    Error = error = IDS_EXP_UNEXPECTEDCHAR;
                    errorPos1 = (int)(src - varText);
                    errorPos2 = errorPos1 + 1;
                    return FALSE;
                }

                // this is a variable; find the closing bracket
                const WCHAR* closePar = ++src;
                BOOL quote = FALSE;
                while (*closePar != 0)
                {
                    if (*closePar == L'\'')
                        quote = !quote;
                    if (*closePar == L')' && !quote)
                        break;
                    closePar++;
                }

                if (*closePar != L')')
                {
                    Error = error = IDS_EXP_UNMATCHEDPAR;
                    errorPos1 = (int)(src - varText);
                    errorPos2 = (int)(closePar - varText);
                    return FALSE;
                }

                // find the ':' separating the variable name from the argument
                const WCHAR* colon = src;
                quote = FALSE;
                while (*colon != 0)
                {
                    if (*colon == L'\'')
                        quote = !quote;
                    if (*colon == L')' && !quote)
                        break;
                    if (*colon == L':' && !quote)
                        break;
                    colon++;
                }

                if (colon - src == 0)
                {
                    Error = error = IDS_EXP_EMPTYSTR;
                    errorPos2 = errorPos1 = (int)(src - varText + 1);
                    return FALSE;
                }

                // find the variable in the list
                CVariableEntry* entry = variables;
                for (; entry->Name; entry++)
                    if (CompareIEx(entry->Name, (int)wcslen(entry->Name), src, (int)(colon - src)) == 0)
                        break;

                if (!entry->Name)
                {
                    Error = error = IDS_EXP_VARNOTFOUND;
                    errorPos1 = (int)(src - varText);
                    errorPos2 = (int)(colon - varText);
                    return FALSE;
                }

                std::unique_ptr<CVariable> variable(entry->Alloc());
                if (*colon == L':')
                    colon++;
                const WCHAR *pos1, *pos2;
                if (!variable->SetArguments(colon, closePar, error, pos1, pos2))
                {
                    Error = error;
                    errorPos1 = (int)(pos1 - varText);
                    errorPos2 = (int)(pos2 - varText);
                    return FALSE;
                }

                if (tmp > Temp.Get())
                {
                    if (!append(new CPlainText(Temp.Get(), tmp)))
                    {
                        Error = error = IDS_LOWMEM;
                        errorPos1 = errorPos2 = 0;
                        return FALSE;
                    }
                    tmp = Temp.Get();
                }
                if (!append(variable.release()))
                {
                    Error = error = IDS_LOWMEM;
                    errorPos1 = errorPos2 = 0;
                    return FALSE;
                }

                src = closePar + 1;
                continue;
            }
        }

        // this is regular text
        *tmp++ = *src++;
    }

    if (tmp > Temp.Get())
    {
        if (!append(new CPlainText(Temp.Get(), tmp)))
        {
            Error = error = IDS_LOWMEM;
            errorPos1 = errorPos2 = 0;
            return FALSE;
        }
        tmp = Temp.Get();
    }

    Error = 0;
    return TRUE;
}

int CVarString::Execute(WCHAR* buffer, int max, LPVOID param)
{
    
    WCHAR* string = buffer;
    WCHAR* end = buffer + max;

    int i;
    for (i = 0; i < Stack.Count; i++)
        if (Stack[i]->Expand(string, end, param) < 0)
            return -1;

    if (string >= end)
        return -1;

    *string = 0;

    return (int)(string - buffer);
}
// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later



const WCHAR* VarOriginalName = L"OriginalName";
const WCHAR* VarDrive = L"Drive";
const WCHAR* VarPath = L"Path";
const WCHAR* VarRelativePath = L"RelativePath";
const WCHAR* VarName = L"Name";
const WCHAR* VarNamePart = L"NamePart";
const WCHAR* VarExtPart = L"ExtPart";
const WCHAR* VarSize = L"Size";
const WCHAR* VarTime = L"Time";
const WCHAR* VarDate = L"Date";
const WCHAR* VarCounter = L"Counter";

class CVariableEx : public CVarString::CVariable
{
public:
    // serves only to split arguments, calls SetArgument()
    virtual BOOL SetArguments(const WCHAR* argStart, const WCHAR* argEnd,
                              int& error, const WCHAR*& errorPos1, const WCHAR*& errorPos2)
    {
        const WCHAR* start = argStart;
        const WCHAR* end;
        int state = 0;
        while (start < argEnd)
        {
            end = StrQChr(start, argEnd, L'\'', L',');
            if (end - start > 0)
            {
                if (!SetArgument(start, end, error, errorPos1, errorPos2, state))
                    return FALSE;
            }
            start = end + 1; // skip the comma
        }
        return TRUE;
    };

    virtual BOOL SetArgument(const WCHAR* argStart, const WCHAR* argEnd,
                             int& error, const WCHAR*& errorPos1, const WCHAR*& errorPos2,
                             int& state) = 0;
};

class CVarAlterableString : public CVariableEx
{
    int CutStart, CountStartFrom, CutEnd, CountEndFrom;
    CChangeCase Case;

public:
    CVarAlterableString()
    {
        CutStart = CutEnd = 0;
        CountStartFrom = 1;
        CountEndFrom = -1;
        Case = ccDontChange;
    }

    virtual BOOL SetArgument(const WCHAR* argStart, const WCHAR* argEnd,
                             int& error, const WCHAR*& errorPos1, const WCHAR*& errorPos2,
                             int& state)
    {
        if (state == 0)
        {
            if (CompareIEx(argStart, (int)(argEnd - argStart), L"lower", _countof(L"lower") - 1) == 0)
            {
                Case = ccLower;
                return TRUE;
            }
            if (CompareIEx(argStart, (int)(argEnd - argStart), L"upper", _countof(L"upper") - 1) == 0)
            {
                Case = ccUpper;
                return TRUE;
            }
            if (CompareIEx(argStart, (int)(argEnd - argStart), L"mixed", _countof(L"mixed") - 1) == 0)
            {
                Case = ccMixed;
                return TRUE;
            }
            if (CompareIEx(argStart, (int)(argEnd - argStart), L"stripdia", _countof(L"stripdia") - 1) == 0)
            {
                Case = ccStripDia;
                return TRUE;
            }
        }

        int offs, from = 1;
        if (*argStart == L'-')
        {
            from = -1;
            argStart++;
        }
        if (IsValidInt(argStart, argEnd, FALSE))
        {
            offs = 0;
            for (const WCHAR* digit = argStart; digit < argEnd; ++digit)
            {
                const int value = *digit - L'0';
                if (offs > (INT_MAX - value) / 10) { offs = INT_MAX; break; }
                offs = offs * 10 + value;
            }
            if (state == 0)
            {
                CutStart = offs;
                CountStartFrom = from;
                state = 1;
            }
            else
            {
                CutEnd = offs;
                CountEndFrom = from;
                state = 0;
            }
            return TRUE;
        }
        error = state == 0 ? IDS_EXP_EXPECTCUTORCASE : IDS_EXP_EXPECTENDCUT;
        errorPos1 = argStart;
        errorPos2 = argEnd;
        return FALSE;
    }

    virtual int DoExpand(WCHAR*& string, WCHAR* end,
                         const WCHAR* srcStart, const WCHAR* srcEnd)
    {
        std::vector<size_t> offsets{0};
        for (size_t i = 0, length = srcEnd - srcStart; i < length;)
        {
            i += i + 1 < length && IS_SURROGATE_PAIR(srcStart[i], srcStart[i + 1]) ? 2 : 1;
            offsets.push_back(i);
        }
        const size_t count = offsets.size() - 1;
        const size_t cutStart = min(static_cast<size_t>(CutStart), count);
        const size_t cutEnd = min(static_cast<size_t>(CutEnd), count);
        const WCHAR* s = srcStart + offsets[CountStartFrom > 0 ? cutStart : count - cutStart];
        const WCHAR* e = srcStart + offsets[CountEndFrom > 0 ? cutEnd : count - cutEnd];
        int l = (int)(e - s);
        if (l > 0)
        {
            if (end - string < l)
                return -1;
            if (Case == ccDontChange)
                wmemcpy(string, s, l);
            else
                ChangeCase(Case, string, srcStart, s, e);
            string += l;
            return l;
        }
        return 0;
    }
};

class CVarOriginalName : public CVarAlterableString
{
public:
    static CVarString::CVariable* Alloc() { return new CVarOriginalName(); }

    virtual int Expand(WCHAR*& string, WCHAR* end, LPVOID param)
    {
        CExecuteNewNameParam* p = (CExecuteNewNameParam*)param;
        const WCHAR *strStart, *strEnd;
        switch (p->Spec)
        {
        case rsFileName:
            strStart = p->File->NameW();
            break;
        case rsRelativePath:
            strStart = StripRoot(p->File->FullNameW.c_str(), p->RootLen);
            break;
        case rsFullPath:
            strStart = p->File->FullNameW.c_str();
            break;
        default:
            return -1;
        }
        strEnd = p->File->FullNameW.c_str() + p->File->FullNameW.size();
        return DoExpand(string, end, strStart, strEnd);
    }
};

class CVarDrive : public CVarAlterableString
{
public:
    static CVarString::CVariable* Alloc() { return new CVarDrive(); }

    virtual int Expand(WCHAR*& string, WCHAR* end, LPVOID param)
    {
        CExecuteNewNameParam* p = (CExecuteNewNameParam*)param;

        if (p->Spec == rsFileName || p->Spec == rsRelativePath)
            return 0;

        const WCHAR *strStart, *strEnd;
        strStart = p->File->FullNameW.c_str();
        if (strStart[0] == L'\\' && strStart[1] == L'\\') // UNC
        {
            strEnd = strStart + 2;
            while (*strEnd != 0 && *strEnd != L'\\')
                strEnd++;
            if (*strEnd != 0)
                strEnd++; // '\\'
            while (*strEnd != 0 && *strEnd != L'\\')
                strEnd++;
        }
        else
            strEnd = strStart + 2;

        return DoExpand(string, end, strStart, strEnd);
    }
};

class CVarPath : public CVarAlterableString
{
public:
    static CVarString::CVariable* Alloc() { return new CVarPath(); }

    virtual int Expand(WCHAR*& string, WCHAR* end, LPVOID param)
    {
        CExecuteNewNameParam* p = (CExecuteNewNameParam*)param;

        if (p->Spec == rsFileName || p->Spec == rsRelativePath)
            return 0;

        const WCHAR *strStart, *strEnd;
        strStart = p->File->FullNameW.c_str();
        if (strStart[0] == L'\\' && strStart[1] == L'\\') // UNC
        {
            strStart += 2;
            while (*strStart != 0 && *strStart != L'\\')
                strStart++;
            if (*strStart != 0)
                strStart++; // '\\'
            while (*strStart != 0 && *strStart != L'\\')
                strStart++;
        }
        else
            strStart += 2;

        strEnd = p->File->NameW();

        return DoExpand(string, end, strStart, strEnd);
    }
};

class CVarRelativePath : public CVarAlterableString
{
public:
    static CVarString::CVariable* Alloc() { return new CVarRelativePath(); }

    virtual int Expand(WCHAR*& string, WCHAR* end, LPVOID param)
    {
        CExecuteNewNameParam* p = (CExecuteNewNameParam*)param;

        if (p->Spec == rsFileName)
            return 0;

        const WCHAR *strStart, *strEnd;
        strStart = StripRoot(p->File->FullNameW.c_str(), p->RootLen);
        strEnd = p->File->NameW();

        return DoExpand(string, end, strStart, strEnd);
    }
};

class CVarName : public CVarAlterableString
{
public:
    static CVarString::CVariable* Alloc() { return new CVarName(); }

    virtual int Expand(WCHAR*& string, WCHAR* end, LPVOID param)
    {
        CExecuteNewNameParam* p = (CExecuteNewNameParam*)param;

        const WCHAR *strStart, *strEnd;
        strStart = p->File->NameW();
        strEnd = p->File->FullNameW.c_str() + p->File->FullNameW.size();

        return DoExpand(string, end, strStart, strEnd);
    }
};

class CVarNamePart : public CVarAlterableString
{
public:
    static CVarString::CVariable* Alloc() { return new CVarNamePart(); }

    virtual int Expand(WCHAR*& string, WCHAR* end, LPVOID param)
    {
        CExecuteNewNameParam* p = (CExecuteNewNameParam*)param;

        const WCHAR *strStart, *strEnd;
        strStart = p->File->NameW();
        strEnd = p->File->ExtW();
        if (*strEnd != 0)
            strEnd--; // ext points past the dot

        return DoExpand(string, end, strStart, strEnd);
    }
};

class CVarExtPart : public CVarAlterableString
{
public:
    static CVarString::CVariable* Alloc() { return new CVarExtPart(); }

    virtual int Expand(WCHAR*& string, WCHAR* end, LPVOID param)
    {
        CExecuteNewNameParam* p = (CExecuteNewNameParam*)param;

        const WCHAR *strStart, *strEnd;
        strStart = p->File->ExtW();
        strEnd = p->File->FullNameW.c_str() + p->File->FullNameW.size();

        return DoExpand(string, end, strStart, strEnd);
    }
};

class CVarSize : public CVarString::CVariable
{
public:
    static CVarString::CVariable* Alloc() { return new CVarSize(); }

    virtual int Expand(WCHAR*& string, WCHAR* end, LPVOID param)
    {
        CExecuteNewNameParam* p = (CExecuteNewNameParam*)param;

        if (p->File->IsDir)
            return 0;

        int l = SalPrintf(string, (int)(end - string), L"%I64u", p->File->Size.Value);
        if (l > 0)
            string += l;
        return l;
    }
};

class CVarTime : public CVariableEx
{
    WCHAR* Format;

public:
    CVarTime() { Format = NULL; }
    ~CVarTime()
    {
        if (Format)
            delete[] Format;
    }

    static CVarString::CVariable* Alloc() { return new CVarTime(); }

    virtual BOOL SetArguments(const WCHAR* argStart, const WCHAR* argEnd,
                              int& error, const WCHAR*& errorPos1, const WCHAR*& errorPos2)
    {
        if (argStart < argEnd)
            return CVariableEx::SetArguments(
                argStart, argEnd, error, errorPos1, errorPos2);

        error = IDS_EXP_MISTIMEFORMAT;
        errorPos1 = argStart;
        errorPos2 = argEnd;
        return FALSE;
    }

    virtual BOOL SetArgument(const WCHAR* argStart, const WCHAR* argEnd,
                             int& error, const WCHAR*& errorPos1, const WCHAR*& errorPos2,
                             int& state)
    {
        if (state == 1)
        {
            error = IDS_EXP_UNEXPECTEDARGUMENT;
            errorPos1 = argStart;
            errorPos2 = argEnd;
            return FALSE;
        }

        state = 1;

        int l = (int)(argEnd - argStart);
        WCHAR* fmt = new WCHAR[l + 1];
        wmemcpy(fmt, argStart, l);
        fmt[l] = 0;

        SYSTEMTIME st;
        WCHAR buf[100];
        GetSystemTime(&st);
        if (!GetTimeFormatW(LOCALE_USER_DEFAULT, 0, &st, fmt, buf, 100))
        {
            error = IDS_EXP_INVALIDTIMEFMT;
            errorPos1 = argStart;
            errorPos2 = argEnd;
            delete[] fmt;
            return FALSE;
        }

        Format = fmt;
        return TRUE;
    }

    virtual int Expand(WCHAR*& string, WCHAR* end, LPVOID param)
    {
        CExecuteNewNameParam* p = (CExecuteNewNameParam*)param;

        SYSTEMTIME st;
        FileTimeToSystemTime(&p->File->LastWrite, &st);
        int l = GetTimeFormatW(LOCALE_USER_DEFAULT, 0, &st,
                              Format, string, (int)(end - string)) -
                1;
        if (l > 0)
            string += l;
        return l;
    }
};

class CVarDate : public CVariableEx
{
    WCHAR* Format;

public:
    CVarDate() { Format = NULL; }
    ~CVarDate()
    {
        if (Format)
            delete[] Format;
    }

    static CVarString::CVariable* Alloc() { return new CVarDate(); }

    virtual BOOL SetArguments(const WCHAR* argStart, const WCHAR* argEnd,
                              int& error, const WCHAR*& errorPos1, const WCHAR*& errorPos2)
    {
        if (argStart < argEnd)
            return CVariableEx::SetArguments(
                argStart, argEnd, error, errorPos1, errorPos2);

        error = IDS_EXP_MISDATEFORMAT;
        errorPos1 = argStart;
        errorPos2 = argEnd;
        return FALSE;
    }

    virtual BOOL SetArgument(const WCHAR* argStart, const WCHAR* argEnd,
                             int& error, const WCHAR*& errorPos1, const WCHAR*& errorPos2,
                             int& state)
    {
        if (state == 1)
        {
            error = IDS_EXP_TOOMUCHARGUMENTS;
            errorPos1 = argStart;
            errorPos2 = argEnd;
            return FALSE;
        }

        state = 1;

        int l = (int)(argEnd - argStart);
        WCHAR* fmt = new WCHAR[l + 1];
        wmemcpy(fmt, argStart, l);
        fmt[l] = 0;

        SYSTEMTIME st;
        WCHAR buf[100];
        GetSystemTime(&st);
        if (!GetDateFormatW(LOCALE_USER_DEFAULT, 0, &st, fmt, buf, 100))
        {
            error = IDS_EXP_INVALIDDATEFMT;
            errorPos1 = argStart;
            errorPos2 = argEnd;
            delete[] fmt;
            return FALSE;
        }

        Format = fmt;
        return TRUE;
    }

    virtual int Expand(WCHAR*& string, WCHAR* end, LPVOID param)
    {
        CExecuteNewNameParam* p = (CExecuteNewNameParam*)param;

        SYSTEMTIME st;
        FileTimeToSystemTime(&p->File->LastWrite, &st);
        int l = GetDateFormatW(LOCALE_USER_DEFAULT, 0, &st,
                              Format, string, (int)(end - string)) -
                1;
        if (l > 0)
            string += l;
        return l;
    }
};

class CVarCounter : public CVariableEx
{
    int Start;
    double Step;
    WCHAR Format[3];
    BOOL LeftAlign;
    int Width;
    WCHAR Fill;

public:
    CVarCounter()
    {
        Start = 0;
        Step = 1;
        wcscpy(Format, L"%d");
        LeftAlign = FALSE;
        Width = 0;
        Fill = L' ';
    }

    static CVarString::CVariable* Alloc() { return new CVarCounter(); }

    virtual BOOL SetArgument(const WCHAR* argStart, const WCHAR* argEnd,
                             int& error, const WCHAR*& errorPos1, const WCHAR*& errorPos2,
                             int& state)
    {
        int oldState = state;
        switch (state)
        {
        // expecting 'start'
        case 0:
        {
            if (!IsValidInt(argStart, argEnd, TRUE))
            {
                error = IDS_EXP_EXPECTSTART;
                errorPos1 = argStart;
                errorPos2 = argEnd;
                return FALSE;
            }

            Start = _wtoi(argStart);
            break;
        }

        // expecting 'step'
        case 1:
        {
            if (!IsValidFloat(argStart, argEnd))
            {
                error = IDS_EXP_EXPECTSTEP;
                errorPos1 = argStart;
                errorPos2 = argEnd;
                return FALSE;
            }

            Step = _wtof(argStart);
            break;
        }

        // expecting 'base', 'left-align' or 'width'
        case 2:
        {
            if (argEnd - argStart == 1 && wcschr(L"dxX", *argStart))
            {
                Format[1] = *argStart;
                break;
            }
            state++;
        }

        // expecting 'left-align' or 'width'
        case 3:
        {
            if (argEnd - argStart == 1 && *argStart == L'l')
            {
                LeftAlign = TRUE;
                break;
            }
            state++;
        }

        // expecting 'width'
        case 4:
        {
            if (!IsValidInt(argStart, argEnd, FALSE))
            {
                switch (oldState)
                {
                case 2:
                    error = IDS_EXP_EXPECTBASEALIGNWIDTH;
                    break;
                case 3:
                    error = IDS_EXP_EXPECTALIGNWIDTH;
                    break;
                case 4:
                    error = IDS_EXP_EXPECTWIDTH;
                    break;
                }
                errorPos1 = argStart;
                errorPos2 = argEnd;
                return FALSE;
            }

            Width = _wtoi(argStart);
            break;
        }

        // expecting 'fill'
        case 5:
        {
            if (argEnd - argStart != 1)
            {
                error = IDS_EXP_EXPECTFILL;
                errorPos1 = argStart;
                errorPos2 = argEnd;
                return FALSE;
            }

            Fill = *argStart;
            break;
        }

        default:
        {
            error = IDS_EXP_UNEXPECTEDARGUMENT;
            errorPos1 = argStart;
            errorPos2 = argEnd;
            return FALSE;
        }
        }

        state++;
        return TRUE;
    }

    virtual int Expand(WCHAR*& string, WCHAR* end, LPVOID param)
    {
        CExecuteNewNameParam* p = (CExecuteNewNameParam*)param;

        int l, fill;
        if (Width <= 1 || LeftAlign)
        {
            l = SalPrintf(string, (int)(end - string), Format, (int)(Start + Step * p->Counter));
            if (l < 0)
                return -1;
            fill = Width - l;
            if (fill > 0)
            {
                if (Width > end - string)
                    return -1;
                wmemset(string + l, Fill, fill);
                l = Width;
            }
        }
        else
        {
            WCHAR buffer[50];
            l = SalPrintf(buffer, 50, Format, (int)(Start + Step * p->Counter));
            fill = Width - l;
            if (fill > 0)
            {
                if (Width > end - string)
                    return -1;
                wmemset(string, Fill, fill);
                wmemcpy(string + fill, buffer, l);
                l = Width;
            }
            else
            {
                if (l > end - string)
                    return -1;
                wmemcpy(string, buffer, l);
            }
        }
        string += l;
        return l;
    }
};

CVarString::CVariableEntry NewNameVariables[] =
    {
        VarOriginalName, CVarOriginalName::Alloc,
        VarDrive, CVarDrive::Alloc,
        VarPath, CVarPath::Alloc,
        VarRelativePath, CVarRelativePath::Alloc,
        VarName, CVarName::Alloc,
        VarNamePart, CVarNamePart::Alloc,
        VarExtPart, CVarExtPart::Alloc,
        VarSize, CVarSize::Alloc,
        VarTime, CVarTime::Alloc,
        VarDate, CVarDate::Alloc,
        VarCounter, CVarCounter::Alloc,
        NULL, NULL};
CRenamer::CRenamer(std::wstring& root, int& rootLen)
    : Root(root), RootLen(rootLen)
{
    

    RegExp = RenamerRegexW::CreateRegExp();
}

CRenamer::~CRenamer()
{
    

    RenamerRegexW::ReleaseRegExp(RegExp);
}

BOOL CRenamer::SetOptions(CRenamerOptions* options)
{
    if (!options || options->Spec < rsFileName || options->Spec > rsFullPath ||
        options->FileCase < ccDontChange || options->FileCase > ccStripDia ||
        options->ExtCase < ccDontChange || options->ExtCase > ccStripDia ||
        RootLen < 0 || static_cast<size_t>(RootLen) > Root.size() ||
        (options->Spec == rsRelativePath && RootLen == 0) ||
        options->WideNewName.size() >= 32768 || options->WideSearchFor.size() >= 32768 ||
        options->WideReplaceWith.size() >= 32768)
    {
        Error = IDS_NOTVALID_FILENAME;
        ErrorType = retGenericError;
        ErrorPos1 = ErrorPos2 = 0;
        return FALSE;
    }
    Spec = options->Spec;
    FileCase = options->FileCase;
    ExtCase = options->ExtCase;
    IncludePath = options->IncludePath;

    if (!NewName.Compile(options->WideNewName.c_str(), Error, ErrorPos1, ErrorPos2, NewNameVariables))
    {
        ErrorType = retNewName;
        return FALSE;
    }

    if (options->WideSearchFor.c_str()[0] != L'\0')
    {
        Substitute = TRUE;
        wcscpy(ReplaceWith, options->WideReplaceWith.c_str());
        ReplaceWithLen = (int)wcslen(ReplaceWith);
        WholeWords = options->WholeWords;
        Global = options->Global;
        ExcludeExt = options->ExcludeExt;

        if ((UseRegExp = options->RegExp) != 0)
        {
            unsigned opts = RE_SINGLELINE;
            if (!options->CaseSensitive)
                opts |= RE_CASELES;

            if (!RegExp->RegComp(const_cast<WCHAR*>(options->WideSearchFor.c_str()), opts))
            {
                Error = GetRegExpErrorID(RegExp->GetState());
                ErrorPos1 = 0;
                ErrorPos2 = 0;
                ErrorType = retRegExp;
                return FALSE;
            }

            if (!ValidetaReplacePattern())
                return FALSE;
        }
        else
        {
            SearchText = options->WideSearchFor;
            CaseSensitive = options->CaseSensitive;
        }
    }
    else
        Substitute = FALSE;

    Error = 0;
    return TRUE;
}

int CRenamer::Rename(CSourceFile* file, int counter, WCHAR* newName, WCHAR** newPart)
{
    if (!IsGood() || !file || !newName || file->FullNameW.size() >= 32768 ||
        file->NameOffsetW > file->FullNameW.size() || file->ExtOffsetW > file->FullNameW.size())
        return -1;

    int pathLen = 0;
    if (newPart)
    {
        switch (Spec)
        {
        case rsFileName:
        {
            pathLen = (int)(file->NameOffsetW);
            wmemcpy(newName, file->FullNameW.c_str(), pathLen);
            break;
        }
        case rsRelativePath:
        {
            pathLen = RootLen;
            wmemcpy(newName, Root.c_str(), pathLen);
            if (newName[pathLen - 1] != L'\\')
                newName[pathLen++] = L'\\';
            break;
        }
        case rsFullPath:
            break;
        }
        newName += pathLen;
        *newPart = newName;
    }

    // parameters for expanding the New Name var-string
    CExecuteNewNameParam param;
    param.Spec = Spec;
    param.File = file;
    param.Counter = counter;
    param.RootLen = RootLen;

    int l;
    if (Substitute)
    {
        WCHAR tmp[32768];

        // expand the New Name into a temporary buffer
        l = NewName.Execute(tmp, 32768, &param);
        if (l < 0)
            return -1;
        // l is wcslen(tmp)
        if (ExcludeExt && !file->IsDir) // extensions are searched only for files
        {
            int i = l, namel = l;
            while (--i >= 0 && tmp[i] != L'\\')
            {
                if (tmp[i] == L'.') // ".cvspass" is an extension in Windows
                {
                    namel = i;
                    break;
                }
            }

            // perform the requested substitution in the name
            int substl = UseRegExp ? RESubst(tmp, namel, newName, 32768 - pathLen) : BMSubst(tmp, namel, newName, 32768 - pathLen);

            // dokopirujeme extension
            if (substl < 0 || substl + (l - namel) >= 32768 - pathLen)
                return -1;
            wmemcpy(newName + substl, tmp + namel, l - namel + 1);
            // calculate new name length : substed name len + appended ext len - '\0'
            l = substl + l - namel;
        }
        else
        {
            // perform the requested substitution
            l = UseRegExp ? RESubst(tmp, l, newName, 32768 - pathLen) : BMSubst(tmp, l, newName, 32768 - pathLen);
        }
    }
    else
    {
        // expand the New Name
        l = NewName.Execute(newName, 32768 - pathLen, &param);
    }

    if (l < 0)
        return -1;

    if (FileCase != ccDontChange || ExtCase != ccDontChange)
    {
        WCHAR* filePart = newName + l;
        WCHAR* ext = NULL;
        while (filePart > newName && filePart[-1] != L'\\')
        {
            --filePart;
            if (ext == NULL && *filePart == L'.')
                ext = filePart; // ".cvspass" is an extension in Windows
        }
        if (file->IsDir || ext == NULL)
            ext = newName + l; // extensions are searched only for files

        if (FileCase != ccDontChange)
        {
            WCHAR* s = IncludePath ? newName : filePart;
            ChangeCase(FileCase, s, s, s, ext);
        }
        if (ExtCase != ccDontChange)
            ChangeCase(ExtCase, ext, ext, ext, newName + l);
    }

    return l;
}

int CRenamer::BMSearchForward(const WCHAR* string, int length, int offset)
{
    
    while (offset < length)
    {
        int ret = -1;
        for (int at = offset; at + static_cast<int>(SearchText.size()) <= length; ++at)
            if (CompareStringOrdinal(string + at, static_cast<int>(SearchText.size()), SearchText.c_str(), static_cast<int>(SearchText.size()), !CaseSensitive) == CSTR_EQUAL)
            { ret = at; break; }
        if (ret == -1)
            return -1;

        if (WholeWords)
        {
            // check for a word break
            int prev = ret > 0 && IsAlnum(string[ret - 1]) > 0;
            int start = IsAlnum(string[ret]) > 0;
            int end = IsAlnum(string[ret + static_cast<int>(SearchText.size()) - 1]) > 0;
            int next = ret + static_cast<int>(SearchText.size()) < length &&
                       IsAlnum(string[ret + static_cast<int>(SearchText.size())]) > 0;
            if (prev != start && end != next)
                return ret;
            offset++;
        }
        else
            return ret;
    }
    return -1;
}

BOOL SafeCopy(WCHAR* dest, int max, int& pos, const WCHAR* source, int count)
{
    
    if (count + pos > max)
        return FALSE;
    wmemcpy(dest + pos, source, count);
    pos += count;
    return TRUE;
}

BOOL SafeCopy(WCHAR* dest, int max, int& pos, const WCHAR* source, int count,
              CChangeCase changeCase)
{
    
    if (count + pos > max)
        return FALSE;
    if (changeCase == ccDontChange)
        wmemcpy(dest + pos, source, count);
    else
        ChangeCase(changeCase, dest + pos, source, source, source + count);
    pos += count;
    return TRUE;
}

int CRenamer::BMSubst(const WCHAR* source, int len, WCHAR* dest, int max)
{
    
    int start;
    int pos = 0;
    int offset = 0;

    while ((start = BMSearchForward(source, len, offset)) >= 0)
    {
        // copy the part before the found pattern
        if (!SafeCopy(dest, max, pos, source + offset, start - offset))
            return -1;

        // replace the found pattern with the requested substitution
        if (!SafeCopy(dest, max, pos, ReplaceWith, ReplaceWithLen))
            return -1;

        // move the offset forward
        offset = start + static_cast<int>(SearchText.size());
        if (!Global || offset >= len)
            break;
    }

    // copy the part (including the terminating NULL) after the last found string
    if (!SafeCopy(dest, max, pos, source + offset, len - offset + 1))
        return -1;

    return pos - 1; // do not count the terminating NULL
}

BOOL CRenamer::ValidetaReplacePattern()
{
    
    ErrorType = retReplacePattern;
    const WCHAR* replace = ReplaceWith;
    BOOL bs = FALSE;
    WCHAR paren;
    const WCHAR* numberStart;
    const WCHAR* numberEnd;
    while (*replace)
    {
        // treat '\\' as a regular character
        // if ((bs = *replace == '\\') || *replace == '$')
        if (*replace == L'$')
        {
            replace++;
            paren = 0;
            if (!bs && (*replace == L'(' || *replace == L'{'))
            {
                paren = *replace == L'(' ? L')' : L'}';
                replace++;
            }
            if (IsDigit(*replace))
            {
                numberStart = replace;
                int i = 0;
                do
                {
                    const int digit = *replace - L'0';
                    i = i > (INT_MAX - digit) / 10 ? INT_MAX : i * 10 + digit;
                } while (IsDigit(*++replace));
                numberEnd = replace;
                if (paren)
                {
                    if (*replace == L':')
                    {
                        replace++;
                        if (_wcsnicmp(replace, L"lower", _countof(L"lower") - 1) == 0)
                            replace += _countof(L"lower") - 1;
                        else if (_wcsnicmp(replace, L"upper", _countof(L"upper") - 1) == 0)
                            replace += _countof(L"upper") - 1;
                        else if (_wcsnicmp(replace, L"mixed", _countof(L"mixed") - 1) == 0)
                            replace += _countof(L"mixed") - 1;
                        else if (_wcsnicmp(replace, L"stripdia", _countof(L"stripdia") - 1) == 0)
                            replace += _countof(L"stripdia") - 1;
                        else if (*replace != paren)
                        {
                            // expecting a closing bracket or a size definition
                            Error = IDS_REP_EXPCLOSEPAR1;
                            ErrorPos1 = ErrorPos2 = (int)(replace - ReplaceWith);
                            return FALSE;
                        }
                        if (*replace != paren)
                        {
                            // expecting a closing bracket
                            Error = IDS_REP_EXPCLOSEPAR2;
                            ErrorPos1 = ErrorPos2 = (int)(replace - ReplaceWith);
                            return FALSE;
                        }
                    }
                    else
                    {
                        if (*replace != paren)
                        {
                            // expecting a closing bracket or a colon and size definition
                            Error = IDS_REP_EXPCLOSEPAR3;
                            ErrorPos1 = ErrorPos2 = (int)(replace - ReplaceWith);
                            return FALSE;
                        }
                    }
                    replace++;
                }
                if (i >= RegExp->SubExpCount)
                {
                    // reference to an undefined subpattern
                    Error = IDS_REP_BADREF;
                    ErrorPos1 = (int)(numberStart - ReplaceWith);
                    ErrorPos2 = (int)(numberEnd - ReplaceWith);
                    return FALSE;
                }
            }
            else
            {
                if (paren)
                {
                    Error = IDS_EXP_EXPECTSUBNUM1;
                    ErrorPos1 = ErrorPos2 = (int)(replace - ReplaceWith);
                    return FALSE;
                }
                if (!bs && *replace != L'$')
                {
                    Error = IDS_EXP_EXPECTSUBNUM2;
                    ErrorPos1 = ErrorPos2 = (int)(replace - ReplaceWith);
                    return FALSE;
                }
                if (*replace == 0)
                {
                    Error = IDS_EXP_EXPECTSUBNUM2;
                    ErrorPos1 = ErrorPos2 = (int)(replace - ReplaceWith);
                    return FALSE;
                }
                replace++;
            }
        }
        else
            replace++;
    }
    return TRUE;
}

BOOL CRenamer::SafeSubst(WCHAR* dest, int max, int& pos)
{
    
    // the ReplaceWith string must be validated; this is optimized code
    // without syntax checking
    const WCHAR* replace = ReplaceWith;
    BOOL paren;
    while (*replace)
    {
        if (pos == max)
            return FALSE;
        // treat '\\' as a regular character
        // if (*replace == '\\' || *replace == '$')
        if (*replace == L'$')
        {
            paren = FALSE;
            if (*++replace == L'(' || *replace == L'{')
            {
                paren = TRUE;
                replace++;
            }
            if (IsDigit(*replace))
            {
                int i = 0;
                do
                {
                    const int digit = *replace - L'0';
                    i = i > (INT_MAX - digit) / 10 ? INT_MAX : i * 10 + digit;
                } while (IsDigit(*++replace));
                CChangeCase changeCase = ccDontChange;
                if (paren)
                {
                    if (*replace++ == L':') // skip the closing bracket or ':'
                    {
                        // Validation accepts all case spellings of the modifier.
                        switch (ToLower(*replace))
                        {
                        case L'l':
                            changeCase = ccLower;
                            replace += _countof(L"lower");
                            break;
                        case L'u':
                            changeCase = ccUpper;
                            replace += _countof(L"upper");
                            break;
                        case L'm':
                            changeCase = ccMixed;
                            replace += _countof(L"mixed");
                            break;
                        case L's':
                            changeCase = ccStripDia;
                            replace += _countof(L"stripdia");
                            break;
                        default: // '}' nebo ')'
                            replace++;
                            break;
                        }
                    }
                }
                if (i < RegExp->SubExpCount &&
                    !SafeCopy(dest, max, pos, RegExp->Startp[i],
                              (int)(RegExp->Endp[i] - RegExp->Startp[i]), changeCase))
                    return FALSE;
            }
            else
                dest[pos++] = *replace++;
        }
        else
            dest[pos++] = *replace++;
    }
    return TRUE;
}

int CRenamer::RESubst(const WCHAR* source, int len, WCHAR* dest, int max)
{
    
    int pos = 0;
    int offset = 0;
    int skipChar = 0;

    while (RegExp->RegExec((WCHAR*)source, len, offset + skipChar))
    {
        // copy the part before the found pattern
        if (!SafeCopy(dest, max, pos, source + offset,
                      (int)(RegExp->Startp[0] - source - offset)))
            return -1;

        // replace the found pattern with the requested substitution
        if (!SafeSubst(dest, max, pos))
            return -1;

        // move the offset forward
        offset = (int)(RegExp->Endp[0] - source);
        skipChar = RegExp->Endp[0] - RegExp->Startp[0] == 0 ? 1 : 0;
        if (!Global)
            break;
    }

    // copy the part (including the terminating NULL) after the last found string
    if (!SafeCopy(dest, max, pos, source + offset, len - offset + 1))
        return -1;

    return pos - 1; // do not count the terminating NULL
}

// ****************************************************************************

void ChangeCase(CChangeCase change, WCHAR* dst, const WCHAR* src,
                const WCHAR* start, const WCHAR* end)
{
    
    switch (change)
    {
    case ccLower:
        while (start < end)
            *dst++ = LowerCase[*start++];
        return;

    case ccUpper:
        while (start < end)
            *dst++ = UpperCase[*start++];
        return;

    case ccMixed:
    {
        WCHAR prev = start > src ? start[-1] : L' ';
        while (start < end)
        {
            //if (IsCType(prev, C1_SPACE | C1_PUNCT))
            if (!IsAlnum(prev))
            {
                prev = *start;
                *dst++ = UpperCase[*start++];
            }
            else
            {
                prev = *start;
                *dst++ = LowerCase[*start++];
            }
        }
        return;
    }

    case ccStripDia:
        while (start < end)
        {
            WCHAR mapped[8]{};
            const int count = FoldStringW(MAP_COMPOSITE, start, 1, mapped, 8);
            *dst++ = count > 0 && count <= 2 && mapped[0] != 0 ? mapped[0] : *start;
            ++start;
        }
        return;
    }
}

}

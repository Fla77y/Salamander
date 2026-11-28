// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#ifndef QWORD
typedef unsigned __int64 QWORD;
typedef QWORD* LPQWORD;
#define LODWORD(qw) ((DWORD)qw)
#define HIDWORD(qw) ((DWORD)(qw >> 32))
#define MAKEQWORD(lo, hi) (((QWORD)hi << 32) + lo)
#endif

void LoadHistory(HKEY regKey, const char* keyPattern, char** history,
                 char* buffer, int bufferSize,
                 CSalamanderRegistryAbstract* registry);
void SaveHistory(HKEY regKey, const char* keyPattern, char** history,
                 CSalamanderRegistryAbstract* registry);

BOOL FileError(HWND parent, const char* fileName, int error,
               BOOL retry, BOOL* skip, BOOL* skipAll, int title);

BOOL FileOverwrite(HWND parent, const char* fileName1, const char* fileData1,
                   const char* fileName2, const char* fileData2, DWORD attr,
                   int shquestion, int shtitle, BOOL* skip, DWORD* silent);

// ****************************************************************************

class CBuffer
{
public:
    CBuffer(BOOL persistent = FALSE)
    {
        Buffer = NULL;
        Allocated = 0;
        Persistent = persistent;
    }
    ~CBuffer() { Release(); }
    BOOL Reserve(size_t size);
    void Release()
    {
        if (Buffer)
            free(Buffer);
        Buffer = NULL;
        Allocated = 0;
    }
    size_t GetSize() { return Allocated; }

protected:
    void* Buffer;
    size_t Allocated;
    BOOL Persistent;
};

template <class DATA_TYPE>
class TBuffer : public CBuffer
{
public:
    TBuffer(BOOL persistent = FALSE) : CBuffer(persistent) { ; }
    BOOL Reserve(size_t size) { return CBuffer::Reserve(size * sizeof(DATA_TYPE)); }
    DATA_TYPE* Get() { return (DATA_TYPE*)Buffer; }
    size_t GetSize() { return Allocated / sizeof(DATA_TYPE); }
};

// ****************************************************************************

// Exact bridges for the still-ANSI rename script and external text formats.
// Windows Edit may internally wrap a long physical line at 1024 units even
// with ES_AUTOHSCROLL. Rename entries are separated by stored CR/LF only.
class CManualRenameText
{
    std::wstring Text;
    std::vector<std::pair<size_t, size_t>> Lines;

public:
    BOOL Capture(HWND edit)
    {
        if (!IsWindowUnicode(edit)) return FALSE;
        const int units = GetWindowTextLengthW(edit);
        if (units < 0 || units >= INT_MAX / static_cast<int>(sizeof(WCHAR))) return FALSE;
        std::wstring text(units + 1, 0);
        if (GetWindowTextW(edit, &text[0], units + 1) != units) return FALSE;
        text.resize(units);
        std::vector<std::pair<size_t, size_t>> lines;
        for (size_t begin = 0;;)
        {
            size_t end = text.find_first_of(L"\r\n", begin);
            if (end == std::wstring::npos) end = text.size();
            lines.emplace_back(begin, end - begin);
            if (end == text.size()) break;
            begin = end + 1;
            if (text[end] == L'\r' && begin < text.size() && text[begin] == L'\n') ++begin;
        }
        Text.swap(text);
        Lines.swap(lines);
        return TRUE;
    }
    int CopyLine(size_t index, TBuffer<WCHAR>& output) const
    {
        const size_t units = index < Lines.size() ? Lines[index].second : 0;
        if (units > 32767 || !output.Reserve(units + 1)) return -1;
        if (units) wmemcpy(output.Get(), Text.data() + Lines[index].first, units);
        output.Get()[units] = 0;
        return static_cast<int>(units);
    }
    size_t Count() const
    {
        size_t count = Lines.size();
        while (count && Lines[count - 1].second == 0) --count;
        return count;
    }
    size_t Start(size_t index) const { return index < Lines.size() ? Lines[index].first : Text.size(); }
    size_t LineForOffset(size_t offset) const
    {
        size_t index = 0;
        while (index + 1 < Lines.size() && Lines[index + 1].first <= offset) ++index;
        return index;
    }
};

BOOL ReadManualTextAnsi(HWND edit, TBuffer<char>& result, DWORD& length);
int ReadManualLineWide(HWND edit, int index, TBuffer<WCHAR>& result);
int ReadManualLineAnsi(HWND edit, int index, char* result, int capacity);
BOOL SetManualTextFromAnsi(HWND edit, const char* text, size_t length,
                           BOOL replaceSelection, BOOL undo);

struct CVarStrHelpMenuItem
{
    int MenuItemStringID;
    const char* VariableName;
    BOOL(*FParameterGetValue)
    (HWND parent, char* buffer);
    CVarStrHelpMenuItem* SubMenu;
};

BOOL SelectVarStrVariable(HWND parent, int x, int y,
                          CVarStrHelpMenuItem* helpMenu, char* buffer, BOOL varStr);

// ****************************************************************************

const char* StrQChr(const char* start, const char* end, char q, char c);
BOOL IsValidInt(const char* begin, const char* end, BOOL isSigned);
BOOL IsValidFloat(const char* begin, const char* end);
int GetRegExpErrorID(CRegExpErrors err);
char* StripRoot(char* path, int rootLen);
enum CRenameSpec;
BOOL ValidateFileName(const char* name, int len, CRenameSpec spec,
                      BOOL* skip, BOOL* skipAll);
int CutTrailingDots(char* name, int len, CRenameSpec spec);
inline const char* GetNextPathComponent(const char* name)
{
    while (*name != '\\' && *name != 0)
        name++;
    return name;
}
BOOL GetOpenFileName(HWND parent, const char* title, const char* filter,
                     char* buffer, BOOL save = FALSE);

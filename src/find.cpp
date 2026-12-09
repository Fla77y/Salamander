// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
// CommentsTranslationProject: TRANSLATED

#include "precomp.h"

#include "cfgdlg.h"
#include "find.h"
#include "common/legacy_find_query.h"
#include "common/win32_unicode_panel_name.h"
#include "md5.h"
#include <algorithm>
#include <memory>
#include <mutex>

std::wstring FindNamedHistory[FIND_NAMED_HISTORY_SIZE];
std::wstring FindLookInHistory[FIND_LOOKIN_HISTORY_SIZE];
char* FindGrepHistory[FIND_GREP_HISTORY_SIZE];
static std::mutex FindTextHistoryMutex;

CFindOptions FindOptions;
static Salamander::WideLegacyFindIgnoreRules DefaultFindIgnoreRules()
{
    return {{true, L"\\System Volume Information"}, {false, L"Local Settings\\Temporary Internet Files"}};
}
static Salamander::WideLegacyFindIgnoreRuleStore FindIgnoreRules(DefaultFindIgnoreRules());
CFindDialogQueue FindDialogQueue("Find Dialogs");

HANDLE FindDialogContinue = NULL;

HACCEL FindDialogAccelTable = NULL;

const char* FINDOPTIONSITEM_ITEMNAME_REG = "ItemName";
const char* FINDOPTIONSITEM_SUBDIRS_REG = "SubDirectories";
const char* FINDOPTIONSITEM_WHOLEWORDS_REG = "WholeWords";
const char* FINDOPTIONSITEM_CASESENSITIVE_REG = "CaseSensitive";
const char* FINDOPTIONSITEM_HEXMODE_REG = "HexMode";
const char* FINDOPTIONSITEM_REGULAR_REG = "RegularExpresions";
const char* FINDOPTIONSITEM_AUTOLOAD_REG = "AutoLoad";
const wchar_t* FINDOPTIONSITEM_NAMED_REG = L"Named";
const wchar_t* FINDOPTIONSITEM_LOOKIN_REG = L"LookIn";
const char* FINDOPTIONSITEM_GREP_REG = "Grep";

const wchar_t* FINDIGNOREITEM_PATH_REG = L"Path";
const char* FINDIGNOREITEM_ENABLED_REG = "Enabled";

// following variable was used up to Altap Salamander 2.5,
// where we switched to CFilterCriteria with its Save/Load
const char* OLD_FINDOPTIONSITEM_EXCLUDEMASK_REG = "ExcludeMask";

//*********************************************************************************
//
// InitializeFind, ReleaseFind
//

BOOL InitializeFind()
{
    int i;
    for (i = 0; i < FIND_GREP_HISTORY_SIZE; i++)
        FindGrepHistory[i] = NULL;

    FindDialogContinue = HANDLES(CreateEvent(NULL, FALSE, FALSE, NULL));
    if (FindDialogContinue == NULL)
    {
        TRACE_E("Unable to create FindDialogContinue event.");
        return FALSE;
    }

    FindDialogAccelTable = HANDLES(LoadAccelerators(HInstance, MAKEINTRESOURCE(IDA_FINDDIALOGACCELS)));
    if (FindDialogAccelTable == NULL)
    {
        TRACE_E("Unable to load accelerators for Find dialog.");
        return FALSE;
    }
    return TRUE;
}

void ClearFindHistory(BOOL dataOnly)
{
    int i;
    {
        const std::lock_guard<std::mutex> lock(FindTextHistoryMutex);
        for (auto& text : FindNamedHistory)
            text.clear();
        for (auto& text : FindLookInHistory)
            text.clear();
    }

    for (i = 0; i < FIND_GREP_HISTORY_SIZE; i++)
    {
        if (FindGrepHistory[i] != NULL)
        {
            free(FindGrepHistory[i]);
            FindGrepHistory[i] = NULL;
        }
    }

    // we should also clear the comboboxes of open windows
    if (!dataOnly)
    {
        FindDialogQueue.BroadcastMessage(WM_USER_CLEARHISTORY, 0, 0);
    }
}

void ReleaseFind()
{
    ClearFindHistory(TRUE); // we only release data
    if (FindDialogContinue != NULL)
        HANDLES(CloseHandle(FindDialogContinue));
}

//*********************************************************************************
//
// CFindOptionsItem
//

CFindOptionsItem::CFindOptionsItem()
{
    // Internal
    ItemName[0] = 0;

    // Find dialog
    SubDirectories = TRUE;
    WholeWords = FALSE;
    CaseSensitive = FALSE;
    HexMode = FALSE;
    RegularExpresions = FALSE;

    AutoLoad = FALSE;

    GrepText[0] = 0;
}

CFindOptionsItem&
CFindOptionsItem::operator=(const CFindOptionsItem& s)
{
    // Internal
    lstrcpy(ItemName, s.ItemName);

    memmove(&Criteria, &s.Criteria, sizeof(Criteria));

    // Find dialog
    SubDirectories = s.SubDirectories;
    WholeWords = s.WholeWords;
    CaseSensitive = s.CaseSensitive;
    HexMode = s.HexMode;
    RegularExpresions = s.RegularExpresions;

    AutoLoad = s.AutoLoad;

    NamedText = s.NamedText;
    LookInText = s.LookInText;
    lstrcpy(GrepText, s.GrepText);

    return *this;
}

void CFindOptionsItem::BuildItemName()
{
    // The ANSI menu caption is presentation only. Saving or applying an
    // option always uses the separate, owned UTF-16 query values.
    const std::wstring caption = L"\"" + NamedText + L"\" " +
        LoadStrW(IDS_FF_IN) + L" \"" + LookInText + L"\"";
    size_t units = (std::min)(caption.size(), _countof(ItemName) - 1);
    int bytes = 0;
    while (units > 0)
    {
        if (caption[units - 1] >= 0xd800 && caption[units - 1] <= 0xdbff)
            --units;
        bytes = WideCharToMultiByte(CP_ACP, 0, caption.data(), static_cast<int>(units),
                                    ItemName, _countof(ItemName) - 1, NULL, NULL);
        if (bytes > 0)
            break;
        --units;
    }
    ItemName[bytes] = '\0';
}

// REG_SZ values written by the old A APIs already reside in the registry as
// UTF-16. Reading them with W preserves existing data without a new format.
static bool LoadFindText(HKEY key, const wchar_t* name, std::wstring& value, int limit)
try
{
    value.clear();
    DWORD bytes = 0;
    if (RegGetValueW(key, NULL, name, RRF_RT_REG_SZ, NULL, NULL, &bytes) != ERROR_SUCCESS ||
        bytes == 0 || bytes % sizeof(wchar_t) != 0 || bytes > limit * sizeof(wchar_t))
        return false;
    std::wstring text(bytes / sizeof(wchar_t), L'\0');
    if (RegGetValueW(key, NULL, name, RRF_RT_REG_SZ, NULL, text.data(), &bytes) != ERROR_SUCCESS)
        return false;
    text.resize(wcslen(text.c_str()));
    value = std::move(text);
    return true;
}
catch (const std::bad_alloc&)
{
    TRACE_E(LOW_MEMORY);
    return false;
}

static bool SaveFindText(HKEY key, const wchar_t* name, const std::wstring& value)
{
    const DWORD bytes = static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t));
    const LSTATUS status = RegSetValueExW(key, name, 0, REG_SZ,
        reinterpret_cast<const BYTE*>(value.c_str()), bytes);
    if (status != ERROR_SUCCESS)
        TRACE_E("Cannot write Find text to the registry, error " << status);
    return status == ERROR_SUCCESS;
}

void LoadFindTextHistory(HKEY key, const char* name, std::wstring history[], int count, int textLimit)
{
    const std::lock_guard<std::mutex> lock(FindTextHistoryMutex);
    for (int i = 0; i < count; ++i)
        history[i].clear();
    HKEY historyKey;
    if (!OpenKey(key, name, historyKey))
        return;
    for (int i = 0; i < count; ++i)
    {
        wchar_t number[12];
        _itow_s(i + 1, number, 10);
        if (!LoadFindText(historyKey, number, history[i], textLimit))
            break;
    }
    CloseKey(historyKey);
}

void SaveFindTextHistory(HKEY key, const char* name, const std::wstring history[], int count, BOOL clear)
{
    const std::lock_guard<std::mutex> lock(FindTextHistoryMutex);
    HKEY historyKey;
    if (!CreateKey(key, name, historyKey))
        return;
    ClearKey(historyKey);
    if (!clear)
    {
        for (int i = 0; i < count && !history[i].empty(); ++i)
        {
            wchar_t number[12];
            _itow_s(i + 1, number, 10);
            if (!SaveFindText(historyKey, number, history[i]))
                break;
        }
    }
    CloseKey(historyKey);
}

std::vector<std::wstring> GetFindTextHistory(std::wstring history[], int count, const std::wstring* newEntry)
{
    const std::lock_guard<std::mutex> lock(FindTextHistoryMutex);
    auto end = history + count;
    if (newEntry != NULL && !newEntry->empty())
    {
        auto entry = std::find(history, end, *newEntry);
        if (entry == end)
        {
            entry = end - 1;
            *entry = *newEntry;
        }
        std::rotate(history, entry, entry + 1);
    }
    const auto activeEnd = std::find_if(history, end, [](const std::wstring& value) { return value.empty(); });
    return {history, activeEnd};
}

BOOL CFindOptionsItem::Save(HKEY hKey)
{
    // optimize registry size by storing only non-default values;
    // before saving, we need to clear the key we’re going to save into
    CFindOptionsItem def;

    if (strcmp(ItemName, def.ItemName) != 0)
        SetValue(hKey, FINDOPTIONSITEM_ITEMNAME_REG, REG_SZ, ItemName, -1);
    if (SubDirectories != def.SubDirectories)
        SetValue(hKey, FINDOPTIONSITEM_SUBDIRS_REG, REG_DWORD, &SubDirectories, sizeof(DWORD));
    if (WholeWords != def.WholeWords)
        SetValue(hKey, FINDOPTIONSITEM_WHOLEWORDS_REG, REG_DWORD, &WholeWords, sizeof(DWORD));
    if (CaseSensitive != def.CaseSensitive)
        SetValue(hKey, FINDOPTIONSITEM_CASESENSITIVE_REG, REG_DWORD, &CaseSensitive, sizeof(DWORD));
    if (HexMode != def.HexMode)
        SetValue(hKey, FINDOPTIONSITEM_HEXMODE_REG, REG_DWORD, &HexMode, sizeof(DWORD));
    if (RegularExpresions != def.RegularExpresions)
        SetValue(hKey, FINDOPTIONSITEM_REGULAR_REG, REG_DWORD, &RegularExpresions, sizeof(DWORD));
    if (AutoLoad != def.AutoLoad)
        SetValue(hKey, FINDOPTIONSITEM_AUTOLOAD_REG, REG_DWORD, &AutoLoad, sizeof(DWORD));
    if (!NamedText.empty())
        SaveFindText(hKey, FINDOPTIONSITEM_NAMED_REG, NamedText);
    if (!LookInText.empty())
        SaveFindText(hKey, FINDOPTIONSITEM_LOOKIN_REG, LookInText);
    if (strcmp(GrepText, def.GrepText) != 0)
        SetValue(hKey, FINDOPTIONSITEM_GREP_REG, REG_SZ, GrepText, -1);

    // advanced options
    Criteria.Save(hKey);
    return TRUE;
}

BOOL CFindOptionsItem::Load(HKEY hKey, DWORD cfgVersion)
{
    GetValue(hKey, FINDOPTIONSITEM_ITEMNAME_REG, REG_SZ, ItemName, ITEMNAME_TEXT_LEN);
    GetValue(hKey, FINDOPTIONSITEM_SUBDIRS_REG, REG_DWORD, &SubDirectories, sizeof(DWORD));
    GetValue(hKey, FINDOPTIONSITEM_WHOLEWORDS_REG, REG_DWORD, &WholeWords, sizeof(DWORD));
    GetValue(hKey, FINDOPTIONSITEM_CASESENSITIVE_REG, REG_DWORD, &CaseSensitive, sizeof(DWORD));
    GetValue(hKey, FINDOPTIONSITEM_HEXMODE_REG, REG_DWORD, &HexMode, sizeof(DWORD));
    GetValue(hKey, FINDOPTIONSITEM_REGULAR_REG, REG_DWORD, &RegularExpresions, sizeof(DWORD));
    GetValue(hKey, FINDOPTIONSITEM_AUTOLOAD_REG, REG_DWORD, &AutoLoad, sizeof(DWORD));
    LoadFindText(hKey, FINDOPTIONSITEM_NAMED_REG, NamedText, NAMED_TEXT_LEN);
    LoadFindText(hKey, FINDOPTIONSITEM_LOOKIN_REG, LookInText, LOOKIN_TEXT_LEN);
    GetValue(hKey, FINDOPTIONSITEM_GREP_REG, REG_SZ, GrepText, GREP_TEXT_LEN);

    if (cfgVersion <= 13)
    {
        // conversion of old values

        // exclude mask
        BOOL excludeMask = FALSE;
        GetValue(hKey, OLD_FINDOPTIONSITEM_EXCLUDEMASK_REG, REG_DWORD, &excludeMask, sizeof(DWORD));
        if (excludeMask)
        {
            if (NamedText.size() == NAMED_TEXT_LEN - 1)
            {
                NamedText.pop_back();
                if (NamedText.back() >= 0xd800 && NamedText.back() <= 0xdbff)
                    NamedText.pop_back();
            }
            NamedText.insert(NamedText.begin(), L'|');
        }

        Criteria.LoadOld(hKey);
    }
    else
        Criteria.Load(hKey);

    return TRUE;
}

//*********************************************************************************
//
// CFindOptions
//

CFindOptions::CFindOptions()
    : Items(20, 10)
{
}

BOOL CFindOptions::Save(HKEY hKey)
{
    ClearKey(hKey);

    HKEY subKey;
    char buf[30];
    int i;
    for (i = 0; i < Items.Count; i++)
    {
        itoa(i + 1, buf, 10);
        if (CreateKey(hKey, buf, subKey))
        {
            Items[i]->Save(subKey);
            CloseKey(subKey);
        }
        else
            break;
    }
    return TRUE;
}

BOOL CFindOptions::Load(HKEY hKey, DWORD cfgVersion)
{
    HKEY subKey;
    char buf[30];
    int i = 1;
    strcpy(buf, "1");
    Items.DestroyMembers();
    while (OpenKey(hKey, buf, subKey))
    {
        CFindOptionsItem* item = new CFindOptionsItem();
        if (item == NULL)
        {
            TRACE_E(LOW_MEMORY);
            break;
        }
        item->Load(subKey, cfgVersion);
        Items.Add(item);
        if (!Items.IsGood())
        {
            Items.ResetState();
            delete item;
            break;
        }
        itoa(++i, buf, 10);
        CloseKey(subKey);
    }

    return TRUE;
}

BOOL CFindOptions::Load(CFindOptions& source)
{
    CFindOptionsItem* item;
    Items.DestroyMembers();
    int i;
    for (i = 0; i < source.Items.Count; i++)
    {
        item = new CFindOptionsItem();
        if (item == NULL)
        {
            TRACE_E(LOW_MEMORY);
            return FALSE;
        }
        *item = *source.Items[i];
        Items.Add(item);
        if (!Items.IsGood())
        {
            delete item;
            Items.ResetState();
            return FALSE;
        }
    }
    return TRUE;
}

BOOL CFindOptions::Add(CFindOptionsItem* item)
{
    Items.Add(item);
    if (!Items.IsGood())
    {
        Items.ResetState();
        return FALSE;
    }
    return TRUE;
}

//*********************************************************************************
//
// CFindIgnoreItem
//

CFindIgnoreItem::CFindIgnoreItem()
{
    Enabled = TRUE;
    Type = fiitUnknow;
}

//*********************************************************************************
//
// CFindIgnore
//

CFindIgnore::CFindIgnore()
    : Items(5, 5)
{
}

void CFindIgnore::Reset()
{
    Items.DestroyMembers();
    for (const auto& rule : DefaultFindIgnoreRules())
        Add(rule.Enabled, rule.Path.c_str());
}

BOOL SaveFindIgnoreRules(HKEY hKey)
try
{
    const auto rules = FindIgnoreRules.Snapshot();
    if (!ClearKey(hKey))
        return FALSE;

    int index = 0;
    for (const auto& rule : rules)
    {
        HKEY subKey;
        char buf[30];
        itoa(++index, buf, 10);
        if (!CreateKey(hKey, buf, subKey))
            return FALSE;

        bool saved = SaveFindText(subKey, FINDIGNOREITEM_PATH_REG, rule.Path);
        if (saved && !rule.Enabled)
        {
            const DWORD enabled = FALSE; // save only when disabled
            saved = SetValue(subKey, FINDIGNOREITEM_ENABLED_REG, REG_DWORD, &enabled, sizeof(enabled)) != FALSE;
        }
        CloseKey(subKey);
        if (!saved)
            return FALSE;
    }
    return TRUE;
}
catch (const std::bad_alloc&)
{
    TRACE_E(LOW_MEMORY);
    return FALSE;
}

BOOL LoadFindIgnoreRules(HKEY hKey, DWORD cfgVersion)
try
{
    Salamander::WideLegacyFindIgnoreRules rules;
    for (int index = 1; ; ++index)
    {
        HKEY subKey;
        wchar_t number[30];
        swprintf_s(number, _countof(number), L"%d", index);
        const LSTATUS opened = HANDLES_Q(RegOpenKeyExW(hKey, number, 0, KEY_READ, &subKey));
        if (opened == ERROR_FILE_NOT_FOUND)
            break;
        if (opened != ERROR_SUCCESS)
            return FALSE;

        std::wstring path;
        const bool loaded = LoadFindText(subKey, FINDIGNOREITEM_PATH_REG, path,
                                        Salamander::kFindIgnoreTextLimit + 1);
        DWORD enabled = TRUE;
        DWORD bytes = sizeof(enabled);
        const LSTATUS enabledStatus = RegGetValueW(subKey, NULL, L"Enabled",
            RRF_RT_REG_DWORD, NULL, &enabled, &bytes);
        HANDLES(RegCloseKey(subKey));
        if (!loaded || (enabledStatus != ERROR_SUCCESS && enabledStatus != ERROR_FILE_NOT_FOUND))
        {
            TRACE_E("Cannot load Find ignore rule " << index);
            return FALSE; // do not publish a truncated or partial list
        }
        if (enabledStatus == ERROR_FILE_NOT_FOUND)
            enabled = TRUE; // saved only when disabled
        // Keep this old default rule but clear its checkbox for migrated profiles.
        if (cfgVersion < 32 && path == L"Local Settings\\Temporary Internet Files")
            enabled = FALSE;
        rules.push_back({enabled != FALSE, std::move(path)});
        if (index == INT_MAX)
            return FALSE;
    }

    FindIgnoreRules.Replace(std::move(rules));
    return TRUE;
}
catch (const std::bad_alloc&)
{
    TRACE_E(LOW_MEMORY);
    return FALSE;
}

BOOL CFindIgnore::LoadPublishedRules()
try
{
    for (const auto& rule : FindIgnoreRules.Snapshot())
        if (!Add(rule.Enabled, rule.Path.c_str()))
            return FALSE;
    return TRUE;
}
catch (const std::bad_alloc&)
{
    TRACE_E(LOW_MEMORY);
    return FALSE;
}

BOOL CFindIgnore::CopyRules(Salamander::WideLegacyFindIgnoreRules& rules)
try
{
    Salamander::WideLegacyFindIgnoreRules copy;
    copy.reserve(Items.Count);
    for (int i = 0; i < Items.Count; ++i)
        copy.push_back({At(i)->Enabled != FALSE, At(i)->Path});
    rules.swap(copy);
    return TRUE;
}
catch (const std::bad_alloc&)
{
    TRACE_E(LOW_MEMORY);
    return FALSE;
}

void PublishFindIgnoreRules(Salamander::WideLegacyFindIgnoreRules rules)
{
    FindIgnoreRules.Replace(std::move(rules));
}

BOOL CFindIgnore::PreparePublishedRules(DWORD& error)
try
{
    return Prepare(FindIgnoreRules.Snapshot(), error);
}
catch (const std::bad_alloc&)
{
    error = ERROR_NOT_ENOUGH_MEMORY;
    return FALSE;
}

// Preserve rule spelling in the editor and registry. Only the worker's
// private compiled copy gets the historical leading/trailing separators.
static bool PrepareFindIgnorePath(std::wstring_view input, std::wstring& path,
                                  CFindIgnoreItemType& type, DWORD& error)
{
    path.clear();
    if (input.size() > Salamander::kFindIgnoreTextLimit)
    {
        error = ERROR_FILENAME_EXCED_RANGE;
        return false;
    }
    const size_t first = input.find_first_not_of(L' ');
    if (first == std::wstring_view::npos || input.find(L'\0') != std::wstring_view::npos)
    {
        error = ERROR_INVALID_NAME;
        return false;
    }
    input.remove_prefix(first);
    const auto driveLetter = [](wchar_t ch) {
        return (ch >= L'a' && ch <= L'z') || (ch >= L'A' && ch <= L'Z');
    };
    // Match the ordinary UTF-16 spelling used by SearchDirectory; accept
    // only the two supported explicit extended disk namespaces.
    if (input.substr(0, 4) == L"\\\\?\\")
    {
        if (input.size() >= 8 &&
            CompareStringOrdinal(input.data() + 4, 4, L"UNC\\", 4, TRUE) == CSTR_EQUAL)
        {
            path = L"\\\\";
            input.remove_prefix(8);
        }
        else if (input.size() >= 7 && driveLetter(input[4]) &&
                 input[5] == L':' && input[6] == L'\\')
            input.remove_prefix(4);
        else
        {
            error = ERROR_INVALID_NAME;
            return false;
        }
    }
    if (input.empty() || input.find_first_of(L"?*") != std::wstring_view::npos)
    {
        error = ERROR_INVALID_NAME;
        return false;
    }
    path.append(input);
    type = fiitRelative;
    if (path.compare(0, 2, L"\\\\") == 0 ||
        (path.size() >= 2 && driveLetter(path[0]) && path[1] == L':'))
        type = fiitFull;
    else if (path.front() == L'\\')
        type = fiitRooted;
    else
        path.insert(path.begin(), L'\\');

    if (path.back() != L'\\')
        path.push_back(L'\\');
    error = ERROR_SUCCESS;
    return true;
}

BOOL IsFindIgnorePathValid(std::wstring_view path)
try
{
    std::wstring prepared;
    CFindIgnoreItemType type;
    DWORD error;
    return PrepareFindIgnorePath(path, prepared, type, error);
}
catch (const std::bad_alloc&)
{
    TRACE_E(LOW_MEMORY);
    return FALSE;
}

BOOL CFindIgnore::Prepare(const Salamander::WideLegacyFindIgnoreRules& rules, DWORD& error)
{
    for (const auto& rule : rules)
    {
        if (rule.Enabled)
        {
            CFindIgnoreItemType type;
            std::wstring prepared;
            if (!PrepareFindIgnorePath(rule.Path, prepared, type, error))
                return FALSE;
            if (!Add(TRUE, rule.Path))
            {
                error = ERROR_NOT_ENOUGH_MEMORY;
                return FALSE;
            }
            auto* item = Items[Items.Count - 1];
            item->Type = type;
            item->PreparedPath = std::move(prepared);
        }
    }
    error = ERROR_SUCCESS;
    return TRUE;
}

const char* SkipRoot(const char* path)
{
    if (path[0] == '\\' && path[1] == '\\') // UNC
    {
        const char* s = path + 2;
        while (*s != 0 && *s != '\\')
            s++;
        if (*s != 0)
            s++; // '\\'
        while (*s != 0 && *s != '\\')
            s++;
        return s;
    }
    else
    {
        return path + 2;
    }
}

static size_t FindRootSeparator(std::wstring_view path)
{
    if (path.substr(0, 2) == L"\\\\")
    {
        const size_t serverEnd = path.find(L'\\', 2);
        return serverEnd == std::wstring_view::npos ? serverEnd : path.find(L'\\', serverEnd + 1);
    }
    return 2; // skip the drive letter and colon
}

BOOL CFindIgnore::Contains(std::wstring_view path, size_t startPathLen)
{
    for (int i = 0; i < Items.Count; ++i)
    {
        const CFindIgnoreItem* item = Items[i];
        const auto& rule = item->PreparedPath;
        const auto matchesAt = [&](size_t offset) {
            // An explicitly chosen search root overrides the Ignore list.
            return offset <= path.size() && rule.size() <= path.size() - offset &&
                   offset + rule.size() > startPathLen &&
                   CompareStringOrdinal(path.data() + offset, static_cast<int>(rule.size()),
                                        rule.c_str(), static_cast<int>(rule.size()), TRUE) == CSTR_EQUAL;
        };
        switch (item->Type)
        {
        case fiitFull:
            if (matchesAt(0))
                return TRUE;
            break;
        case fiitRooted:
            if (matchesAt(FindRootSeparator(path)))
                return TRUE;
            break;
        case fiitRelative:
            for (size_t offset = path.find(L'\\'); offset != std::wstring_view::npos;
                 offset = path.find(L'\\', offset + 1))
                if (matchesAt(offset))
                    return TRUE;
            break;
        }
    }
    return FALSE;
}

BOOL CFindIgnore::Move(int srcIndex, int dstIndex)
{
    CFindIgnoreItem* tmp = Items[srcIndex];
    if (srcIndex < dstIndex)
    {
        int i;
        for (i = srcIndex; i < dstIndex; i++)
            Items[i] = Items[i + 1];
    }
    else
    {
        int i;
        for (i = srcIndex; i > dstIndex; i--)
            Items[i] = Items[i - 1];
    }
    Items[dstIndex] = tmp;
    return TRUE;
}

BOOL CFindIgnore::Add(BOOL enabled, std::wstring_view path)
try
{
    std::unique_ptr<CFindIgnoreItem> item(new CFindIgnoreItem);
    if (!item)
        return FALSE;
    item->Enabled = enabled;
    item->Path.assign(path);
    Items.Add(item.get());
    if (!Items.IsGood())
    {
        Items.ResetState();
        return FALSE;
    }
    item.release();
    return TRUE;
}
catch (const std::bad_alloc&)
{
    TRACE_E(LOW_MEMORY);
    return FALSE;
}

BOOL AddFindIgnoreRule(std::wstring_view path)
try
{
    if (!IsFindIgnorePathValid(path))
        return FALSE;
    FindIgnoreRules.EnableOrAppend(std::wstring(path), [](std::wstring_view left, std::wstring_view right) {
        if (right.empty())
            return false;
        if (!left.empty() && left.back() == L'\\')
            left.remove_suffix(1);
        if (right.back() == L'\\')
            right.remove_suffix(1);
        return left.size() == right.size() &&
               (left.empty() ||
                CompareStringOrdinal(left.data(), static_cast<int>(left.size()),
                                     right.data(), static_cast<int>(right.size()), TRUE) == CSTR_EQUAL);
    });
    return TRUE;
}
catch (const std::bad_alloc&)
{
    TRACE_E(LOW_MEMORY);
    return FALSE;
}

BOOL CFindIgnore::Set(int index, BOOL enabled, std::wstring_view path)
try
{
    if (index < 0 || index >= Items.Count)
    {
        TRACE_E("Index is out of range");
        return FALSE;
    }
    std::wstring copy(path);
    CFindIgnoreItem* item = Items[index];
    item->Path.swap(copy);
    item->Enabled = enabled;
    return TRUE;
}
catch (const std::bad_alloc&)
{
    TRACE_E(LOW_MEMORY);
    return FALSE;
}

//*********************************************************************************
//
// CDuplicateCandidates
//
// Container for CFoundFilesData when searching for duplicate files.
// 1) In the first phase, all files matching the Find criteria are added
//    to the CDuplicateCandidates object using the Add method.
// 2) Then the Examine() method is called which sorts the array using data->FindDupFlags criteria. If file contents
//    are compared, MD5 digests are calculated for potentially identical files.
//    Then, the array is sorted again and single files are removed so
//    Only files that appear at least twice remain in the array.
//    These get a Group variable so that sets can be distinguished in the result window.
//

class CDuplicateCandidates : public TIndirectArray<CFoundFilesData>
{
public:
    CDuplicateCandidates() : TIndirectArray<CFoundFilesData>(2000, 4000) {}

    // - loading/calculating MD5 digests
    // - removing single files
    // - setting the Group variable
    // - setting the Different flag
    void Examine(CGrepData* data);

protected:
    // compares two records using criteria byName, bySize and byMD5
    // byPath is a criterium with the lowest priority and is used only for clearer output
    int CompareFunc(CFoundFilesData* f1, CFoundFilesData* f2, BOOL byName, BOOL bySize, BOOL byMD5, BOOL byPath);

    // sort stored files by byName, bySize and byMD5 criteria
    void QuickSort(int left, int right, BOOL byName, BOOL bySize, BOOL byMD5);

    // goes through all stored items and uses CompareFunc to identify those that
    // appear only once; those are then removed from the array
    // before calling this method, the array must be sorted with QuickSort
    void RemoveSingleFiles(BOOL byName, BOOL bySize, BOOL byMD5);

    // Goes through all stored items and uses CompareFunc to assign them
    // to groups; alternates the Different bit for the groups (0, 1, 0, 1, 0, 1, ...)
    // before calling this method, the array must be sorted with QuickSort
    void SetDifferentFlag(BOOL byName, BOOL bySize, BOOL byMD5);

    // goes through all stored items and uses the Different flag to assign
    // Group values; groups are numbered increasingly (0, 1, 2, 3, 4, 5, ...)
    void SetGroupByDifferentFlag();

    // compute MD5 from the file 'file'
    // 'progress' is the numeric value shown in the status bar (optimized so we do not
    // update the same porgress repeatedly)
    // 'readSize' holds the number of bytes read so far across all files
    // 'totalSize' is the total number of bytes of all files for which the MD5 digest
    // will be determined
    // the method returns TRUE, if the MD5 value was successfully read; the digest is stored at
    // (BYTE*)data->Group
    // the method returns FALSE on read errors or when the user aborts the operation
    // (then, cancellation is requested through data->StopRequested)
    BOOL GetMD5Digest(CGrepData* data, CFoundFilesData* file,
                      int* progress, CQuadWord* readSize, const CQuadWord* totalSize);
};

int CDuplicateCandidates::CompareFunc(CFoundFilesData* f1, CFoundFilesData* f2,
                                      BOOL byName, BOOL bySize, BOOL byMD5, BOOL byPath)
{
    int res;
    if (bySize)
    {
        if (byName)
            res = f1->CompareName(*f2);
        else
            res = 0;
        if (res == 0)
        {
            if (f1->Size < f2->Size)
                res = -1;
            else
            {
                if (f1->Size == f2->Size)
                {
                    if (!byMD5 || f1->Size == CQuadWord(0, 0))
                        res = 0;
                    else
                        res = memcmp((void*)f1->Group, (void*)f2->Group, MD5_DIGEST_SIZE);
                }
                else
                    res = 1;
            }
        }
    }
    else
    {
        // byName && !bySize
        res = f1->CompareName(*f2);
    }
    if (byPath && res == 0)
        res = RegSetStrICmp(f1->Path, f2->Path);
    return res;
}

void CDuplicateCandidates::QuickSort(int left, int right, BOOL byName, BOOL bySize, BOOL byMD5)
{

LABEL_QuickSort:

    int i = left, j = right;
    CFoundFilesData* pivot = At((i + j) / 2);

    do
    {
        while (CompareFunc(At(i), pivot, byName, bySize, byMD5, TRUE) < 0 && i < right)
            i++;
        while (CompareFunc(pivot, At(j), byName, bySize, byMD5, TRUE) < 0 && j > left)
            j--;

        if (i <= j)
        {
            CFoundFilesData* swap = At(i);
            At(i) = At(j);
            At(j) = swap;
            i++;
            j--;
        }
    } while (i <= j);

    // the following code was replaced by a version that uses substantially less stack space (max. log(N) recursion depth)
    //  if (left < j) QuickSort(left, j, byName, bySize, byMD5);
    //  if (i < right) QuickSort(i, right, byName, bySize, byMD5);

    if (left < j)
    {
        if (i < right)
        {
            if (j - left < right - i) // both halves must be sorted: send the smaller half to recursion and handle the other via "goto"
            {
                QuickSort(left, j, byName, bySize, byMD5);
                left = i;
                goto LABEL_QuickSort;
            }
            else
            {
                QuickSort(i, right, byName, bySize, byMD5);
                right = j;
                goto LABEL_QuickSort;
            }
        }
        else
        {
            right = j;
            goto LABEL_QuickSort;
        }
    }
    else
    {
        if (i < right)
        {
            left = i;
            goto LABEL_QuickSort;
        }
    }
}

#define DUPLICATES_BUFFER_SIZE 16384 // buffer size for MD5 calculation

static HANDLE OpenFindResultForReading(const Salamander::LegacyFindUtf16Identity& identity)
{
    const auto path = identity.FullPath();
    const std::wstring wide(path.begin(), path.end());
    std::wstring extended;
    DWORD error = ERROR_SUCCESS;
    if (!Salamander::TryMakeExtendedLengthPath(wide.c_str(), extended, error))
    {
        SetLastError(error);
        return INVALID_HANDLE_VALUE;
    }
    return HANDLES_Q(CreateFileW(extended.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                 NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL));
}

BOOL CDuplicateCandidates::GetMD5Digest(CGrepData* data, CFoundFilesData* file,
                                        int* progress, CQuadWord* readSize, const CQuadWord* totalSize)
{
    const auto identity = file->UnicodeIdentity.FullPath();
    const std::wstring widePath(identity.begin(), identity.end());

    data->SearchingText->Set(widePath.c_str()); // set the current file

    // open the file for reading with sequential access
    HANDLE hFile = OpenFindResultForReading(file->UnicodeIdentity);
    if (hFile != INVALID_HANDLE_VALUE)
    {
        BYTE buffer[DUPLICATES_BUFFER_SIZE];
        MD5 context;
        DWORD read; // number of bytes that were actually read
        while (TRUE)
        {
            // read a segment from file 'file' into 'buffer'
            if (!ReadFile(hFile, buffer, DUPLICATES_BUFFER_SIZE, &read, NULL))
            {
                // error reading the file
                DWORD err = GetLastError();
                HANDLES(CloseHandle(hFile));

                char buf[MAX_PATH + 100];
                sprintf(buf, LoadStr(IDS_ERROR_READING_FILE2), GetErrorText(err));
                FIND_LOG_ITEM log;
                log.Flags = FLI_ERROR;
                log.Text = buf;
                log.Path = widePath.c_str();
                SendMessage(data->HWindow, WM_USER_ADDLOG, (WPARAM)&log, 0);

                return FALSE;
            }

            // does the user want to stop the operation?
            if (data->StopRequested.load(std::memory_order_relaxed))
            {
                HANDLES(CloseHandle(hFile));
                return FALSE;
            }

            // if anything was read, update the MD5
            if (read > 0)
            {
                context.update(buffer, read);

                // compute and display progress (if the 'progress' value changed)
                *readSize += CQuadWord(read, 0);
                wchar_t buff[2];
                int newProgress = *readSize >= *totalSize ? (totalSize->Value == 0 ? 0 : 100) : (int)((*readSize * CQuadWord(100, 0)) / *totalSize).Value;
                if (newProgress != *progress)
                {
                    *progress = newProgress;
                    buff[0] = static_cast<wchar_t>(newProgress); // pass the numeric value directly instead of a string
                    buff[1] = 0;
                    data->SearchingText2->Set(buff); // update the total progress
                }
            }

            // if fewer bytes were read than the buffer size, we are done
            if (read != DUPLICATES_BUFFER_SIZE)
                break;
        }
        HANDLES(CloseHandle(hFile));

        context.finalize();
        memcpy((BYTE*)file->Group, context.digest, MD5_DIGEST_SIZE);

        return TRUE;
    }
    else
    {
        // error occured while opening the file
        DWORD err = GetLastError();

        char buf[MAX_PATH + 100];
        sprintf(buf, LoadStr(IDS_ERROR_OPENING_FILE2), GetErrorText(err));
        FIND_LOG_ITEM log;
        log.Flags = FLI_ERROR;
        log.Text = buf;
        log.Path = widePath.c_str();
        SendMessage(data->HWindow, WM_USER_ADDLOG, (WPARAM)&log, 0);

        return FALSE;
    }
}

void CDuplicateCandidates::RemoveSingleFiles(BOOL byName, BOOL bySize, BOOL byMD5)
{
    if (Count == 0)
        return;

    CFoundFilesData* lastData = Count > 0 ? At(Count - 1) : NULL;
    int lastDataIndex = Count - 1;
    BOOL lastIsSingle = TRUE;
    int i;
    for (i = Count - 2; i >= 0; i--)
    {
        if (CompareFunc(At(i), lastData, byName, bySize, byMD5, FALSE) == 0)
        {
            lastIsSingle = FALSE;
        }
        else
        {
            if (lastIsSingle)
            {
                // lastData points to an item that occurs only once; remove it
                Delete(lastDataIndex);
            }
            lastDataIndex = i;
            lastData = At(i);
            lastIsSingle = TRUE;
        }
    }
    if (lastIsSingle)
    {
        // lastData points to an item that occurs only once; remove it
        Delete(lastDataIndex);
    }
}

void CDuplicateCandidates::SetDifferentFlag(BOOL byName, BOOL bySize, BOOL byMD5)
{
    if (Count == 0)
        return;

    CFoundFilesData* lastData = NULL;
    int different = 0;
    if (Count > 0)
    {
        lastData = At(0);
        lastData->Different = different;
    }
    int i;
    for (i = 1; i < Count; i++)
    {
        CFoundFilesData* data = At(i);
        if (CompareFunc(data, lastData, byName, bySize, byMD5, FALSE) == 0)
        {
            data->Different = different;
        }
        else
        {
            different++;
            if (different > 1)
                different = 0;
            lastData = data;
            lastData->Different = different;
        }
    }
}

void CDuplicateCandidates::SetGroupByDifferentFlag()
{
    if (Count == 0)
        return;

    CFoundFilesData* lastData = NULL;
    DWORD custom = 0;
    if (Count > 0)
    {
        lastData = At(0);
        lastData->Group = custom;
    }
    int i;
    for (i = 1; i < Count; i++)
    {
        CFoundFilesData* data = At(i);
        if (data->Different == lastData->Different)
        {
            data->Group = custom;
        }
        else
        {
            custom++;
            lastData = data;
            lastData->Group = custom;
        }
    }
}

void CDuplicateCandidates::Examine(CGrepData* data)
{
    if (Count == 0)
        return;

    // we received a list of found files matching the criteria

    // extract criteria for duplicate search
    BOOL byName = (data->FindDupFlags & FIND_DUPLICATES_NAME) != 0;
    BOOL bySize = (data->FindDupFlags & FIND_DUPLICATES_SIZE) != 0;
    BOOL byContent = bySize && (data->FindDupFlags & FIND_DUPLICATES_CONTENT) != 0;

    // search completed, preparing results (MD5 computation may still follow)
    data->SearchingText->Set(LoadStr(IDS_FIND_DUPS_RESULTS));

    // sort them by the selected criteria
    QuickSort(0, Count - 1, byName, bySize, FALSE);

    // remove items that occur only once
    RemoveSingleFiles(byName, bySize, FALSE);

    CMD5Digest* digest = NULL;
    if (byContent)
    {
        // for files larger than 0 bytes we'll compute MD5
        // allocate memory for MD5 digests at once

        // determine the number of files with size greater than 0 bytes
        DWORD count = 0;
        int i;
        for (i = 0; i < Count; i++)
        {
            CFoundFilesData* file = At(i);
            if (file->Size > CQuadWord(0, 0))
                count++;
        }

        if (count > 0)
        {
            // allocate memory for MD5 digests in one array
            digest = (CMD5Digest*)malloc(count * sizeof(CMD5Digest));
            if (digest == NULL)
            {
                TRACE_E(LOW_MEMORY);
                return;
            }

            // set up the pointers
            CMD5Digest* iterator = digest;
            for (i = 0; i < Count; i++)
            {
                CFoundFilesData* file = At(i);
                if (file->Size > CQuadWord(0, 0))
                {
                    file->Group = (DWORD_PTR)iterator;
                    iterator++;
                }
                else
                    file->Group = 0;
            }

            // determine total file size for progress
            CQuadWord totalSize(0, 0);
            for (i = 0; i < Count; i++)
                totalSize += At(i)->Size;

            // retrieve the MD5 digest of files
            CQuadWord readSize(0, 0);
            int progress = -1;
            for (i = Count - 1; i >= 0; i--)
            {
                CFoundFilesData* file = At(i);
                if (file->Size > CQuadWord(0, 0))
                {
                    if (!GetMD5Digest(data, file, &progress, &readSize, &totalSize))
                    {
                        if (data->StopRequested.load(std::memory_order_relaxed))
                        {
                            // the user wants to stop searching
                            // trim the unprocessed items
                            int j;
                            for (j = 0; j <= i; j++)
                                Delete(0);
                            break; // show at least the duplicates found so far
                        }
                        // an error occurred during reading the file but the user wants to continue
                        // exclude the file from candidates
                        Delete(i);
                    }
                }
            }

            // search finished, preparing results
            data->SearchingText->Set(LoadStr(IDS_FIND_DUPS_RESULTS));

            // sort the files again
            if (Count > 0)
                QuickSort(0, Count - 1, byName, bySize, TRUE);

            // remove items that occur only once
            RemoveSingleFiles(byName, bySize, TRUE);
        }
    }

    // set the Different bit
    SetDifferentFlag(byName, bySize, byContent);

    if (digest != NULL)
        free(digest);

    // assign numbers starting from 0 to the Group variable
    // files with the same Different bit will share the same value
    SetGroupByDifferentFlag();

    // add them to the listview
    int i;
    for (i = 0; i < Count; i++)
    {
        data->FoundFilesListView->Add(At(i));
        if (!data->FoundFilesListView->IsGood())
        {
            TRACE_E(LOW_MEMORY);
            data->FoundFilesListView->ResetState();
            // cut off items that were not added
            int j;
            for (j = Count - 1; j >= i; j--)
                Delete(j);
            // detach the already added ones
            DetachMembers();
            return;
        }
    }
    DetachMembers();
    return;
}

//*********************************************************************************
//
// CSearchForData
//

bool TryFindTextToAnsi(const std::wstring& text, char* output, int capacity)
try
{
    return WideCharToMultiByte(CP_ACP, 0, text.c_str(), -1, output, capacity, NULL, NULL) > 0 &&
           (text.empty() || Salamander::IsExactAnsiName(output, text.c_str()));
}
catch (const std::bad_alloc&)
{
    TRACE_E(LOW_MEMORY);
    return false;
}

// The Unicode Find window's Advanced button still checks the short-root bridge.
bool TryLegacyFindWorkerRoot(const std::wstring& directory, char (&path)[MAX_PATH])
{
    if (directory.empty() || !TryFindTextToAnsi(directory, path, _countof(path)))
        return false;
    size_t length = strlen(path);
    const bool addSeparator = path[length - 1] != '\\';
    if (length + addSeparator + 1 >= _countof(path))
        return false;
    if (addSeparator)
    {
        path[length++] = '\\';
        path[length] = '\0';
    }
    return true;
}

//*********************************************************************************
//
// Search engine
//

#define SEARCH_SIZE 10000 // must be greater than the maximum string length

int SearchForward(CGrepData* data, char* txt, int size, int off)
{
    if (size < 0)
        return -1;
    int curOff = off, curSize = min(SEARCH_SIZE, size - curOff);
    int found;
    while (!data->StopRequested.load(std::memory_order_relaxed))
    {
        if (curSize >= data->SearchData.GetLength())
            found = data->SearchData.SearchForward(txt + curOff, curSize, 0); // find
        else
            break; // not found
        if (found == -1)
        {
            curOff += curSize - data->SearchData.GetLength() + 1;
            curSize = min(SEARCH_SIZE, size - curOff);
        }
        else
            return curOff + found;
    }
    return -1;
}

//
// ****************************************************************************

static bool IsFindWordSeparator(char value) noexcept
{
    const auto byte = static_cast<unsigned char>(value);
    return byte != '_' && IsNotAlphaNorNum[byte] != FALSE;
}

BOOL TestFileContentAux(BOOL& ok, CQuadWord& fileOffset, const CQuadWord& totalSize,
                        DWORD viewSize, const wchar_t* path, char* txt, CGrepData* data)
{
    __try
    {
        if (data->Regular)
        {
            char *beg, *end, *nextBeg, *totalEnd, *endLimit;
            //      BOOL EOL_NULL = TRUE;
            BOOL EOL_CR = data->EOL_CR;
            BOOL EOL_LF = data->EOL_LF;
            BOOL EOL_CRLF = data->EOL_CRLF;
            beg = txt;
            totalEnd = txt + viewSize;

            while (!data->StopRequested.load(std::memory_order_relaxed) && beg < totalEnd)
            {
                end = beg;
                endLimit = totalEnd - beg > GREP_LINE_LEN ? beg + GREP_LINE_LEN : totalEnd;
                nextBeg = NULL;
                do
                {
                    if (*end > '\r')
                        end++;
                    else
                    {
                        if (*end == '\r')
                        {
                            if (end + 1 < totalEnd && *(end + 1) == '\n' && EOL_CRLF)
                            {
                                nextBeg = end + 2;
                                break;
                            }
                            else
                            {
                                if (EOL_CR &&
                                    (end + 1 < totalEnd ||                              // it was able to test that there is no LF there
                                     !EOL_CRLF ||                                       // LF should not be considered an EOL
                                     fileOffset + CQuadWord(viewSize, 0) >= totalSize)) // it is the end of the file
                                {
                                    nextBeg = end + 1;
                                    break;
                                }
                            }
                        }
                        else
                        {
                            if (*end == '\n' && EOL_LF || *end == 0 /*&& EOL_NULL*/)
                            {
                                nextBeg = end + 1;
                                break;
                            }
                        }
                        end++;
                    }
                } while (end < endLimit);
                if (nextBeg == NULL)
                    nextBeg = end;

                // A fragment reaching the regex line limit is processed in
                // this view. Only a fragment reaching the actual view end
                // needs another view to see whether its line continues.
                if (end == totalEnd && fileOffset + CQuadWord(viewSize, 0) < totalSize)
                {
                    fileOffset += CQuadWord(DWORD(beg - txt), 0);
                    return TRUE; // continue with the next file view
                }

                // line: beg->end
                if (data->RegExp.SetLine(beg, end))
                {
                    int foundLen, start = 0;

                GREP_REGEXP_NEXT:

                    int found = data->RegExp.SearchForward(start, foundLen);
                    if (found != -1)
                    {
                        if (data->WholeWords)
                        {
                            if ((found == 0 || IsFindWordSeparator(beg[found - 1])) &&
                                (found + foundLen == (end - beg) || IsFindWordSeparator(beg[found + foundLen])))
                            {
                                ok = TRUE; // found
                                break;
                            }
                            start = found + 1;
                            if (start < end - beg)
                                goto GREP_REGEXP_NEXT;
                        }
                        else
                        {
                            ok = TRUE; // found
                            break;
                        }
                    }
                }
                else
                {
                    FIND_LOG_ITEM log;
                    log.Flags = FLI_ERROR;
                    log.Text = data->RegExp.GetLastErrorText();
                    log.Path = NULL;
                    SendMessage(data->HWindow, WM_USER_ADDLOG, (WPARAM)&log, 0);
                    return FALSE; // do not search this file further
                }

                beg = nextBeg;
            }
            // line ends exactly at the end of the view segment (may also be the end of the file)
            if (beg >= totalEnd)
                fileOffset += CQuadWord(viewSize, 0); // advance the offset to continue searching
        }
        else
        {
            int off = 0;
            while (1)
            {
                off = SearchForward(data, txt, viewSize, off);
                if (off != -1)
                {
                    if (data->WholeWords)
                    {
                        if ((fileOffset + CQuadWord(off, 0) == CQuadWord(0, 0) ||                                        // beginning of the file
                             off > 0 && IsFindWordSeparator(txt[off - 1])) &&                                           // not at the start of the buffer and no letter or digit before the pattern
                            (fileOffset + CQuadWord(off, 0) + CQuadWord(data->SearchData.GetLength(), 0) >= totalSize || // end of the file
                             (DWORD)(off + data->SearchData.GetLength()) < viewSize &&                                   // not at the end of the buffer
                                 IsFindWordSeparator(txt[off + data->SearchData.GetLength()]))) // no letter or digit after the pattern
                        {
                            ok = TRUE; // found
                            break;
                        }
                        off++;
                    }
                    else
                    {
                        ok = TRUE; // found
                        break;
                    }
                }
                else
                    break; // not found or terminated
            }
            if (!ok && !data->StopRequested.load(std::memory_order_relaxed)) // not found and not interrupted
            {
                if (fileOffset + CQuadWord(viewSize, 0) < totalSize &&
                    CQuadWord(data->SearchData.GetLength() + 1, 0) < CQuadWord(viewSize, 0))
                {
                    fileOffset = fileOffset + CQuadWord(viewSize, 0) - CQuadWord(data->SearchData.GetLength() + 1, 0);
                }
                else
                    fileOffset = totalSize; // the pattern cannot be in the file anymore
            }
        }
        return TRUE; // continue searching (unless we are at the end of the file)
    }
    __except (HandleFileException(GetExceptionInformation(), txt, viewSize))
    {
        // file error
        FIND_LOG_ITEM log;
        log.Flags = FLI_ERROR;
        log.Text = LoadStr(IDS_FILEREADERROR2);
        log.Path = path;
        SendMessage(data->HWindow, WM_USER_ADDLOG, (WPARAM)&log, 0);
        ok = FALSE;   // not found
        return FALSE; // do not continue searching
    }
}

#ifdef OPENSAL_ENABLE_ISOLATED_TEST_CONFIG
static bool IsFindMappingFailureFixture(const std::wstring& path)
{
    std::wstring fixture(path.size() + 1, L'\0');
    const DWORD length = GetEnvironmentVariableW(L"OPENSAL_GUI_FIND_MAP_FAILURE_FIXTURE",
                                                fixture.data(), static_cast<DWORD>(fixture.size()));
    return length != 0 && length == path.size() &&
           fixture.compare(0, length, path) == 0;
}

// Temporary isolated Baseline diagnostics, independent of the environment
// under investigation. Only the disposable GUID fixture is eligible.
static void TraceIsolatedFindMapping(const Salamander::LegacyFindUtf16Identity& identity,
                                     bool enumeration, bool grep, DWORD access,
                                     bool mapped, DWORD mappingError) noexcept
{
    if (identity.Name().compare(0, 12, u"map-failure-") != 0)
        return;

    try
    {
        const auto fullPath = identity.FullPath();
        const std::wstring path(fullPath.begin(), fullPath.end());
        const std::wstring marker = L"\\find\\log-map-failure\\";
        const auto pos = path.rfind(marker);
        if (pos == std::wstring::npos ||
            path.find(L'\\', pos + marker.size()) != std::wstring::npos)
            return;
        const std::wstring root = path.substr(0, pos);
        const auto slash = root.rfind(L'\\');
        if (slash == std::wstring::npos)
            return;
        const std::wstring leaf = root.substr(slash + 1);
        const std::wstring prefix = L"OpenSal-GuiLong-";
        if (leaf.size() != prefix.size() + 32 ||
            leaf.compare(0, prefix.size(), prefix) != 0 ||
            leaf.find_first_not_of(L"0123456789abcdef", prefix.size()) != std::wstring::npos)
            return;

        const std::wstring output = root + L"\\process-temp";
        for (const auto* directory : {&root, &output})
        {
            const DWORD attributes = GetFileAttributesW(directory->c_str());
            if (attributes == INVALID_FILE_ATTRIBUTES ||
                !(attributes & FILE_ATTRIBUTE_DIRECTORY) ||
                (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
                return;
        }

        wchar_t enabled[2]{};
        const DWORD enabledLength = GetEnvironmentVariableW(
            L"OPENSAL_GUI_FIND_MAP_TRACE", enabled, _countof(enabled));
        char id[33]{};
        const DWORD idLength = GetEnvironmentVariableA(
            "OPENSAL_GUI_TEST_ID", id, _countof(id));
        wchar_t temp[MAX_PATH]{};
        const DWORD tempLength = GetTempPathW(_countof(temp), temp);
        const DWORD capacity = GetEnvironmentVariableW(
            L"OPENSAL_GUI_FIND_MAP_FAILURE_FIXTURE", nullptr, 0);
        std::wstring fixture;
        if (capacity && capacity <= 32767)
        {
            fixture.resize(capacity);
            const DWORD actual = GetEnvironmentVariableW(
                L"OPENSAL_GUI_FIND_MAP_FAILURE_FIXTURE", fixture.data(), capacity);
            if (actual && actual < capacity)
                fixture.resize(actual);
            else
                fixture.clear();
        }

        const std::wstring report =
            L"path=" + path + L"\r\nfixture=" + fixture +
            L"\r\npathLength=" + std::to_wstring(path.size()) +
            L"\r\nfixtureLength=" + std::to_wstring(fixture.size()) +
            L"\r\nexactMatch=" + std::to_wstring(path == fixture) +
            L"\r\ngrep=" + std::to_wstring(grep) +
            L"\r\ntraceEnabled=" + std::to_wstring(enabledLength == 1 && enabled[0] == L'1') +
            L"\r\ntestIdLength=" + std::to_wstring(idLength) +
            L"\r\nprocessTemp=" + (tempLength && tempLength < _countof(temp) ?
                                      std::wstring(temp, tempLength) : L"<unavailable>") +
            L"\r\nviewAccess=" + std::to_wstring(access) +
            L"\r\nmapped=" + std::to_wstring(mapped) +
            L"\r\nmappingError=" + std::to_wstring(mappingError) + L"\r\n";
        const std::wstring log = output + (enumeration ? L"\\find-map-enumeration.txt" :
                                                         L"\\find-map-diagnostic.txt");
        HANDLE file = CreateFileW(log.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                                  CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE)
            return;
        const wchar_t bom = 0xfeff;
        DWORD written = 0;
        WriteFile(file, &bom, sizeof(bom), &written, nullptr);
        WriteFile(file, report.data(),
                  static_cast<DWORD>(report.size() * sizeof(wchar_t)), &written, nullptr);
        CloseHandle(file);
    }
    catch (...) {} // diagnostics must not affect the search
}
#endif

static BOOL TestFileContent(DWORD sizeLow, DWORD sizeHigh,
                            const Salamander::LegacyFindUtf16Identity& identity, CGrepData* data, BOOL isLink)
{
    const auto fullPath = identity.FullPath();
    const std::wstring widePath(fullPath.begin(), fullPath.end());
    CQuadWord totalSize(sizeLow, sizeHigh);
    CQuadWord fileOffset(0, 0);
    DWORD viewSize = 0;

    BOOL ok = FALSE;
    if (totalSize > CQuadWord(0, 0) || isLink)
    {
        DWORD err = ERROR_SUCCESS;
        data->SearchingText->Set(widePath.c_str()); // set the current file
        HANDLE hFile = OpenFindResultForReading(identity);
        BOOL getLinkFileSizeErr = FALSE;
        if (hFile != INVALID_HANDLE_VALUE)
        {
            // links have zero file size; size of the target file must be obtained separately
            if (!isLink || SalGetFileSize(hFile, totalSize, err))
            {
                HANDLE mFile = HANDLES(CreateFileMapping(hFile, NULL, PAGE_READONLY,
                                                         0, 0, NULL));
                if (mFile != NULL)
                {
                    CQuadWord allocGran(AllocationGranularity, 0);
                    DWORD viewAccess = FILE_MAP_READ;
#ifdef OPENSAL_ENABLE_ISOLATED_TEST_CONFIG
                    // A writable view of this known read-only mapping fails
                    // on the exact disposable fixture, without changing it.
                    if (IsFindMappingFailureFixture(widePath))
                        viewAccess = FILE_MAP_WRITE;
#endif
                    while (!data->StopRequested.load(std::memory_order_relaxed) && fileOffset < totalSize)
                    {
                        // ensure the offset is aligned to the allocation granularity
                        CQuadWord mapFileOffset(fileOffset);
                        mapFileOffset = (mapFileOffset / allocGran) * allocGran;

                        // calculate the size of the view segment
                        if (CQuadWord(VOF_VIEW_SIZE, 0) <= totalSize - mapFileOffset)
                            viewSize = VOF_VIEW_SIZE;
                        else
                            viewSize = (DWORD)(totalSize - mapFileOffset).Value;

                        // map the file view
                        char* txt = (char*)HANDLES(MapViewOfFile(mFile, viewAccess,
                                                                 mapFileOffset.HiDWord, mapFileOffset.LoDWord,
                                                                 viewSize));
#ifdef OPENSAL_ENABLE_ISOLATED_TEST_CONFIG
                        const DWORD savedMappingError = GetLastError();
                        TraceIsolatedFindMapping(identity, false, true, viewAccess, txt != NULL,
                                                 txt == NULL ? savedMappingError : ERROR_SUCCESS);
                        SetLastError(savedMappingError);
#endif
                        if (txt == NULL)
                        {
                            err = GetLastError();
                            break;
                        }

                        DWORD diff = (DWORD)(fileOffset - mapFileOffset).Value;
                        BOOL err2 = !TestFileContentAux(ok, fileOffset, totalSize, viewSize - diff,
                                                        widePath.c_str(), txt + diff, data);
                        HANDLES(UnmapViewOfFile(txt));
                        if (err2 || ok)
                            break;
                    }

                    HANDLES(CloseHandle(mFile));
                }
                else
                    err = GetLastError();
            }
            else
                getLinkFileSizeErr = TRUE;
            HANDLES(CloseHandle(hFile));
        }
        else
            err = GetLastError();

        if (err != ERROR_SUCCESS || getLinkFileSizeErr)
        {
            char buf[MAX_PATH + 100];
            sprintf(buf, LoadStr(getLinkFileSizeErr ? IDS_GETLINKTGTFILESIZEERROR : IDS_ERROR_OPENING_FILE2),
                    GetErrorText(err));
            FIND_LOG_ITEM log;
            log.Flags = FLI_ERROR;
            log.Text = buf;
            log.Path = widePath.c_str();
            SendMessage(data->HWindow, WM_USER_ADDLOG, (WPARAM)&log, 0);
        }
    }

    return ok;
}

BOOL AddFoundItem(const char* path, const char* name, DWORD sizeLow, DWORD sizeHigh,
                  DWORD attr, const FILETIME* lastWrite, BOOL isDir, CGrepData* data,
                  CDuplicateCandidates* duplicateCandidates, Salamander::LegacyFindUtf16Identity identity)
{
    if (duplicateCandidates != NULL && isDir) // directories are ignored when searching for duplicates
        return TRUE;

    CFoundFilesData* foundData = new CFoundFilesData;
    if (foundData != NULL)
    {
        BOOL good = foundData->Set(path, name,
                                   CQuadWord(sizeLow, sizeHigh),
                                   attr, lastWrite, isDir);
        if (good)
        {
            foundData->UnicodeIdentity = std::move(identity);
            if (duplicateCandidates == NULL)
            {
                // duplicateCandidates == NULL, adding the item to data->FoundFilesListView
                data->FoundFilesListView->Add(foundData);
                if (!data->FoundFilesListView->IsGood())
                {
                    data->FoundFilesListView->ResetState();
                    delete foundData;
                    foundData = NULL;
                }
                else
                {
                    // request a listview redraw after every 100 added items
                    // also after 0.5 seconds has passed since the last redraw
                    // we also call update for each item when grepping
                    if (data->FoundFilesListView->GetCount() >= data->FoundVisibleCount + 100 ||
                        GetTickCount() - data->FoundVisibleTick >= 500
                        /* || data->Grep*/) // a half-second update interval is enough even for grepping
                    {
                        SendMessage(data->HWindow, WM_USER_ADDFILE, 0, 0);
                    }
                    else
                        data->NeedRefresh = TRUE; // we will redraw at latest after 0.5 second
                }
            }
            else
            {
                // duplicateCandidates != NULL, adding the item to duplicateCandidates
                duplicateCandidates->Add(foundData);
                if (!duplicateCandidates->IsGood())
                {
                    duplicateCandidates->ResetState();
                    delete foundData;
                    foundData = NULL;
                }
            }
        }
        else
        {
            delete foundData;
            foundData = NULL;
        }
    }
    if (foundData == NULL)
    {
        FIND_LOG_ITEM log;
        log.Flags = FLI_ERROR;
        log.Text = LoadStr(IDS_CANTSHOWRESULTS);
        log.Path = NULL;
        SendMessage(data->HWindow, WM_USER_ADDLOG, (WPARAM)&log, 0);

        data->StopRequested.store(true, std::memory_order_relaxed);
        return FALSE;
    }
    return TRUE;
}

static void ReportFindPathError(CGrepData* data, const wchar_t* path, DWORD error, bool allowIgnore)
{
    char message[2 * MAX_PATH];
    _snprintf_s(message, _TRUNCATE, LoadStr(IDS_DIRERRORFORMAT), GetErrorText(error));
    FIND_LOG_ITEM log = {static_cast<DWORD>(FLI_ERROR | FLI_DIRECTORY | (allowIgnore ? FLI_IGNORE : 0)), message, path};
    SendMessage(data->HWindow, WM_USER_ADDLOG, reinterpret_cast<WPARAM>(&log), 0);
}

static bool TryGetFindDirectoryLabel(const std::wstring& path, std::string& label)
{
    const int bytes = WideCharToMultiByte(CP_ACP, 0, path.c_str(), -1, NULL, 0, NULL, NULL);
    if (bytes <= 0)
        return false;
    label.resize(bytes);
    if (!TryFindTextToAnsi(path, label.data(), bytes))
    {
        label.clear();
        return false;
    }
    label.pop_back();
    return true;
}

static bool GetFindDirectoryIdentity(const std::wstring& path, BY_HANDLE_FILE_INFORMATION& id)
{
    std::wstring extended;
    DWORD error = ERROR_SUCCESS;
    if (!Salamander::TryMakeExtendedLengthPath(path.c_str(), extended, error))
        return false;
    HANDLE handle = HANDLES_Q(CreateFileW(extended.c_str(), FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS, NULL));
    if (handle == INVALID_HANDLE_VALUE)
        return false;
    const bool ok = GetFileInformationByHandle(handle, &id) &&
        (id.nFileIndexHigh != 0 || id.nFileIndexLow != 0);
    HANDLES(CloseHandle(handle));
    return ok;
}

// Following a directory link is safe only if its target differs from every
// directory on the current branch. The same target may appear on other branches.
static bool CanDescendFindLink(const std::wstring& path, size_t parentLength, size_t rootLength)
{
    BY_HANDLE_FILE_INFORMATION target;
    if (!GetFindDirectoryIdentity(path, target))
        return false;
    while (true)
    {
        BY_HANDLE_FILE_INFORMATION ancestor;
        if (!GetFindDirectoryIdentity(path.substr(0, parentLength), ancestor) ||
            (target.dwVolumeSerialNumber == ancestor.dwVolumeSerialNumber &&
             target.nFileIndexHigh == ancestor.nFileIndexHigh &&
             target.nFileIndexLow == ancestor.nFileIndexLow))
            return false;
        if (parentLength == rootLength)
            return true;
        const auto separator = path.rfind(L'\\', parentLength - 1);
        parentLength = separator <= rootLength ? rootLength : separator;
    }
}

struct FindEnumeration
{
    HANDLE Handle;
    ~FindEnumeration() { HANDLES(FindClose(Handle)); }
};

struct PendingFindDirectory
{
    std::wstring Name;
    size_t ParentLength;
    bool IsLink;
};

static void SearchDirectory(const std::wstring& root, const Salamander::LegacyFindMasks& masks,
                            BOOL includeSubDirs, CGrepData* data,
                            CDuplicateCandidates* duplicateCandidates, CFindIgnore* ignoreList)
{
    std::wstring directory;
    DWORD error = ERROR_SUCCESS;
    if (!Salamander::TryResolveLegacyFindDirectory(root, directory, error))
    {
        ReportFindPathError(data, NULL, error, false);
        return;
    }

    const size_t rootLength = directory.size();
    const size_t startPathLen = rootLength + (directory.back() != L'\\');
    std::vector<PendingFindDirectory> pending{{L"", rootLength, false}};
    while (!pending.empty() && !data->StopRequested.load(std::memory_order_relaxed))
    {
        PendingFindDirectory next = std::move(pending.back());
        pending.pop_back();
        directory.resize(next.ParentLength);
        if (!next.Name.empty())
        {
            if (directory.back() != L'\\')
                directory.push_back(L'\\');
            directory += next.Name;
        }

        std::string label;
        // The ACP directory is reserved for legacy actions and diagnostics.
        TryGetFindDirectoryLabel(directory, label);
        if (next.IsLink && !CanDescendFindLink(directory, next.ParentLength, rootLength))
        {
            ReportFindPathError(data, directory.c_str(), ERROR_CANT_RESOLVE_FILENAME, false);
            continue;
        }
        if (ignoreList != NULL)
        {
            const std::wstring withSlash = directory.back() == L'\\' ? directory : directory + L'\\';
            if (ignoreList->Contains(withSlash, startPathLen))
            {
                FIND_LOG_ITEM log = {FLI_INFO | FLI_DIRECTORY, LoadStr(IDS_FINDLOG_SKIP), withSlash.c_str()};
                SendMessage(data->HWindow, WM_USER_ADDLOG, reinterpret_cast<WPARAM>(&log), 0);
                continue;
            }
        }

        std::wstring pattern = directory;
        if (pattern.back() != L'\\')
            pattern.push_back(L'\\');
        pattern.push_back(L'*');
        std::wstring extended;
        if (!Salamander::TryMakeExtendedLengthPath(pattern.c_str(), extended, error))
        {
            ReportFindPathError(data, directory.c_str(), error, false);
            continue;
        }

        WIN32_FIND_DATAW file;
        HANDLE handle = HANDLES_Q(FindFirstFileW(extended.c_str(), &file));
        if (handle == INVALID_HANDLE_VALUE)
        {
            error = GetLastError();
            if (error != ERROR_FILE_NOT_FOUND && error != ERROR_NO_MORE_FILES)
                ReportFindPathError(data, directory.c_str(), error, true);
            continue;
        }
        FindEnumeration enumeration{handle};
        data->SearchingText->Set(directory.c_str());
        const size_t childBegin = pending.size();
        const std::u16string utf16Directory(directory.begin(), directory.end());
        do
        {
            if (data->NeedRefresh && GetTickCount() - data->FoundVisibleTick >= 500)
            {
                SendMessage(data->HWindow, WM_USER_ADDFILE, 0, 0);
                data->NeedRefresh = FALSE;
            }
            const std::wstring name(file.cFileName);
            if (name.empty() || name == L"." || name == L"..")
                continue;
            const bool isDir = (file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
            const bool isLink = (file.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
            if (isDir && includeSubDirs)
                pending.push_back({name, directory.size(), isLink});

            CQuadWord size(file.nFileSizeLow, file.nFileSizeHigh);
            if ((isDir && data->Grep) ||
                !data->Criteria.Test(file.dwFileAttributes, &size, &file.ftLastWriteTime))
                continue;
            if (!masks.Matches(name))
                continue;
            char ansiName[MAX_PATH];
            if (!TryFindTextToAnsi(name, ansiName, _countof(ansiName)))
                ansiName[0] = '\0'; // no eligible path for ANSI result actions
            Salamander::LegacyFindUtf16Identity identity;
            Salamander::Utf16PathError pathError;
            if (!Salamander::LegacyFindUtf16Identity::TryCreate(utf16Directory,
                    std::u16string(name.begin(), name.end()), identity, pathError))
            {
                ReportFindPathError(data, directory.c_str(),
                    pathError == Salamander::Utf16PathError::PathTooLong ?
                        ERROR_FILENAME_EXCED_RANGE : ERROR_INVALID_NAME, false);
                continue;
            }
#ifdef OPENSAL_ENABLE_ISOLATED_TEST_CONFIG
            const DWORD savedEnumerationError = GetLastError();
            TraceIsolatedFindMapping(identity, true, data->Grep != FALSE, 0, false, ERROR_SUCCESS);
            SetLastError(savedEnumerationError);
#endif
            if (!data->Grep || TestFileContent(file.nFileSizeLow, file.nFileSizeHigh,
                    identity, data, isLink))
            {
                AddFoundItem(label.c_str(), ansiName, file.nFileSizeLow, file.nFileSizeHigh,
                             file.dwFileAttributes, &file.ftLastWriteTime, isDir,
                             data, duplicateCandidates, std::move(identity));
            }
        } while (!data->StopRequested.load(std::memory_order_relaxed) && FindNextFileW(handle, &file));
        if (!data->StopRequested.load(std::memory_order_relaxed))
        {
            error = GetLastError();
            if (error != ERROR_NO_MORE_FILES)
                ReportFindPathError(data, directory.c_str(), error, false);
        }
        // Visit child directories depth-first in their enumeration order.
        std::reverse(pending.begin() + childBegin, pending.end());
    }
}

static void RefineData(const Salamander::LegacyFindMasks& masks, CGrepData* data)
{
    int refineCount = data->FoundFilesListView->GetDataForRefineCount();
    int oldProgress = -1;

    int i;
    for (i = 0; i < refineCount && !data->StopRequested.load(std::memory_order_relaxed); i++)
    {
        if (!data->Grep)
        {
            // if grepping is disabled, show progress in percent
            int progress = (int)((double)i / (double)refineCount * 100.0);
            if (progress != oldProgress)
            {
                char buf[20];
                sprintf(buf, "%d%%", progress);
                data->SearchingText->Set(buf); // update the progress text
                oldProgress = progress;
            }
        }

        CFoundFilesData* refineData = data->FoundFilesListView->GetDataForRefine(i);

        // test the criteria
        BOOL ok = TRUE;

        // attributes, size, date, time
        if (ok && !data->Criteria.Test(refineData->Attr, &refineData->Size, &refineData->LastWrite))
            ok = FALSE;

        const auto& name = refineData->UnicodeIdentity.Name();
        if (ok && !masks.Matches(std::wstring(name.begin(), name.end())))
            ok = FALSE;

        // content
        if (ok && data->Grep)
        {
            if (refineData->IsDir)
                ok = FALSE; // a directory cannot be grepped
            else
            {
                const bool isLink = (refineData->Attr & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
                ok = TestFileContent(refineData->Size.LoDWord, refineData->Size.HiDWord,
                                     refineData->UnicodeIdentity, data, isLink);
            }
        }

        // if refine==1 (intersect) and the item matches, add it
        // if refine==2 (subtract) and the item does not match, add it
        if (data->Refine == 1 && ok ||
            data->Refine == 2 && !ok)
        {
            AddFoundItem(refineData->Path, refineData->Name,
                         refineData->Size.LoDWord, refineData->Size.HiDWord,
                         refineData->Attr, &refineData->LastWrite,
                         refineData->IsDir, data, NULL, refineData->UnicodeIdentity);
        }
    }
}

#ifdef OPENSAL_ENABLE_ISOLATED_TEST_CONFIG
// These events are created by the isolated GUI driver before starting the
// process. Normal binaries do not contain this coordination code.
static HANDLE OpenIsolatedFindEvent(const char* suffix, DWORD access)
{
    char enabled[2];
    if (GetEnvironmentVariableA("OPENSAL_GUI_FIND_TEST_GATE", enabled, _countof(enabled)) != 1 ||
        enabled[0] != '1')
        return NULL;

    char id[33];
    if (GetEnvironmentVariableA("OPENSAL_GUI_TEST_ID", id, _countof(id)) != 32 ||
        strspn(id, "0123456789abcdef") != 32)
        return NULL;

    char name[96];
    _snprintf_s(name, _TRUNCATE, "Local\\OpenSalamander.FindTest.%s.%s", id, suffix);
    return OpenEventA(access, FALSE, name);
}

void SignalIsolatedFindCancellation()
{
    HANDLE cancelled = OpenIsolatedFindEvent("cancelled", EVENT_MODIFY_STATE);
    if (cancelled != NULL)
    {
        SetEvent(cancelled);
        CloseHandle(cancelled);
    }
}

static void WaitAtIsolatedFindCheckpoint()
{
    HANDLE reached = OpenIsolatedFindEvent("reached", EVENT_MODIFY_STATE);
    if (reached == NULL)
        return;

    HANDLE cancelled = OpenIsolatedFindEvent("cancelled", SYNCHRONIZE);
    if (cancelled != NULL)
    {
        if (SetEvent(reached))
            WaitForSingleObject(cancelled, 15000);
        CloseHandle(cancelled);
    }
    CloseHandle(reached);
}
#endif

unsigned GrepThreadFBody(void* ptr)
try
{
    CALL_STACK_MESSAGE1("GrepThreadFBody()");

    SetThreadNameInVCAndTrace("Grep");
    TRACE_I("Begin");
    //  Sleep(200);  // give the dialog a moment to redraw...
    CGrepData* data = (CGrepData*)ptr;
    data->NeedRefresh = FALSE;
    data->Criteria.PrepareForTest();
#ifdef OPENSAL_ENABLE_ISOLATED_TEST_CONFIG
    WaitAtIsolatedFindCheckpoint();
#endif
    if (data->Refine != 0)
    {
        if (data->Data->Count > 0)
            RefineData(data->Data->At(0)->MasksGroup, data);
    }
    else
    {
        // if we search for duplicates, data are primarily placed into this array
        // after scanning all directories, the array is sorted (by name or by size)
        // if content is checked, MD5 is calculated for ambiguous cases
        // afterwards the data are passed to FoundFilesListView
        std::unique_ptr<CDuplicateCandidates> duplicateCandidates;
        if (data->FindDuplicates)
        {
            duplicateCandidates.reset(new CDuplicateCandidates);
            if (duplicateCandidates == NULL)
            {
                TRACE_E(LOW_MEMORY); // the algorithm will run even without the stack
                data->StopRequested.store(true, std::memory_order_relaxed);
            }
        }

        if (!data->StopRequested.load(std::memory_order_relaxed))
        {
            int i;
            for (i = 0; i < data->Data->Count && !data->StopRequested.load(std::memory_order_relaxed); i++)
            {
                CSearchForData* query = data->Data->At(i);
                CFindIgnore ignoreList;
                DWORD ignoreError = ERROR_SUCCESS;
                if (!ignoreList.PreparePublishedRules(ignoreError))
                {
                    ReportFindPathError(data, query->Directory.c_str(), ignoreError, false);
                    continue;
                }

                SearchDirectory(query->Directory, query->MasksGroup, query->IncludeSubDirs, data,
                                duplicateCandidates.get(), &ignoreList);
            }
        }
        if (duplicateCandidates != NULL)
        {
            if (!data->StopRequested.load(std::memory_order_relaxed))
                duplicateCandidates->Examine(data);
        }
    }

    data->SearchStopped = data->StopRequested.load(std::memory_order_relaxed);
    SendMessage(data->HWindow, WM_USER_ADDFILE, 0, 0); // update the listview
    PostMessage(data->HWindow, WM_USER_FINDFINISHED, data->SearchGeneration, 0);
    TRACE_I("End");
    return 0;
}
catch (const std::bad_alloc&)
{
    auto* data = static_cast<CGrepData*>(ptr);
    data->StopRequested.store(true, std::memory_order_relaxed);
    data->SearchStopped = TRUE;
    FIND_LOG_ITEM log = {FLI_ERROR, LoadStr(IDS_CANTSHOWRESULTS), NULL};
    SendMessage(data->HWindow, WM_USER_ADDLOG, reinterpret_cast<WPARAM>(&log), 0);
    SendMessage(data->HWindow, WM_USER_ADDFILE, 0, 0);
    PostMessage(data->HWindow, WM_USER_FINDFINISHED, data->SearchGeneration, 0);
    return 1;
}

unsigned GrepThreadFEH(void* param)
{
#ifndef CALLSTK_DISABLE
    __try
    {
#endif // CALLSTK_DISABLE
        return GrepThreadFBody(param);
#ifndef CALLSTK_DISABLE
    }
    __except (CCallStack::HandleException(GetExceptionInformation()))
    {
        TRACE_I("Thread Grep: calling ExitProcess(1).");
        //    ExitProcess(1);
        TerminateProcess(GetCurrentProcess(), 1); // harder exit (this call still performs some operations)
        return 1;
    }
#endif // CALLSTK_DISABLE
}

DWORD WINAPI GrepThreadF(void* param)
{
#ifndef CALLSTK_DISABLE
    CCallStack stack;
#endif // CALLSTK_DISABLE
    return GrepThreadFEH(param);
}

//*********************************************************************************
//
// CSearchingString
//

CSearchingString::CSearchingString()
{
    HANDLES(InitializeCriticalSection(&Section));
    Buffer[0] = 0;
    BaseLen = 0;
    Dirty = FALSE;
}

CSearchingString::~CSearchingString()
{
    HANDLES(DeleteCriticalSection(&Section));
}

void CSearchingString::SetBase(const char* buf)
{
    HANDLES(EnterCriticalSection(&Section));
    if (MultiByteToWideChar(CP_ACP, 0, buf, -1, Buffer, Capacity) == 0)
        Buffer[0] = 0;
    BaseLen = lstrlenW(Buffer);
    HANDLES(LeaveCriticalSection(&Section));
}

void CSearchingString::Set(const char* buf)
{
    HANDLES(EnterCriticalSection(&Section));
    // Only localized messages use the ACP overload; paths use UTF-16.
    if (MultiByteToWideChar(CP_ACP, 0, buf, -1, Buffer + BaseLen, Capacity - BaseLen) == 0)
        Buffer[BaseLen] = 0;
    Dirty = TRUE;
    HANDLES(LeaveCriticalSection(&Section));
}

void CSearchingString::Set(const wchar_t* buf)
{
    HANDLES(EnterCriticalSection(&Section));
    lstrcpynW(Buffer + BaseLen, buf, Capacity - BaseLen);
    Dirty = TRUE;
    HANDLES(LeaveCriticalSection(&Section));
}

void CSearchingString::Get(wchar_t* buf, int bufSize)
{
    HANDLES(EnterCriticalSection(&Section));
    lstrcpynW(buf, Buffer, bufSize);
    HANDLES(LeaveCriticalSection(&Section));
}

void CSearchingString::SetDirty(BOOL dirty)
{
    HANDLES(EnterCriticalSection(&Section));
    Dirty = dirty;
    HANDLES(LeaveCriticalSection(&Section));
}

BOOL CSearchingString::GetDirty()
{
    BOOL r;
    HANDLES(EnterCriticalSection(&Section));
    r = Dirty;
    HANDLES(LeaveCriticalSection(&Section));
    return r;
}

//*********************************************************************************
//
// Find Dialog Thread functions
//

struct CTFDData
{
    CFindDialog* FindDialog;
    BOOL Success;
};

unsigned ThreadFindDialogMessageLoopBody(void* parameter)
{
    CALL_STACK_MESSAGE1("ThreadFindDialogMessageLoopBody()");
    BOOL ok;

    { // this block ensures destructors are called properly before calling _end_thread() (see below)
        SetThreadNameInVCAndTrace("FindDialog");
        TRACE_I("Begin");
        CTFDData* data = (CTFDData*)parameter;
        CFindDialog* findDialog = data->FindDialog;
        findDialog->SetZeroOnDestroy(&findDialog); // on WM_DESTROY the pointer is zeroed
                                                   // protection against accessing an invalid pointer
                                                   // from the message loop after the window is destroyed

        data->Success = TRUE;

        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);

        if (findDialog->Create() != NULL)
        {
            SetForegroundWindow(findDialog->HWindow);
            UpdateWindow(findDialog->HWindow);
        }
        else
            data->Success = FALSE;

        ok = data->Success;
        data = NULL;                  // no longer valid afterwards
        SetEvent(FindDialogContinue); // let the main thread continue

        if (ok) // if the window was created, run the message loop
        {
            CALL_STACK_MESSAGE1("ThreadFindDialogMessageLoopBody::message_loop");

            MSG msg;
            HWND findDialogHWindow = findDialog->HWindow; // because of WM_QUIT, when the window will no longer be allocated
            BOOL haveMSG = FALSE;                         // FALSE means GetMessage() should be called in the loop condition
            while (haveMSG || GetMessageW(&msg, NULL, 0, 0) > 0)
            {
                haveMSG = FALSE;
                if ((msg.message == WM_SYSKEYDOWN || msg.message == WM_KEYDOWN) &&
                    msg.wParam != VK_MENU && msg.wParam != VK_CONTROL && msg.wParam != VK_SHIFT)
                    SetCurrentToolTip(NULL, 0); // turn off the tooltip
                // ensure messages reach our menu (avoids the need for a keyboard hook)
                if (findDialog == NULL || !findDialog->IsMenuBarMessage(&msg))
                {
                    if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE && findDialog != NULL)
                        findDialog->SetProcessingEscape(TRUE);
                    if (findDialog == NULL ||
                        (!TranslateAcceleratorW(findDialogHWindow, FindDialogAccelTable, &msg)) &&
                            (!findDialog->ManageHiddenShortcuts(&msg)) &&
                            (!IsDialogMessageW(findDialogHWindow, &msg)))
                    {
                        TranslateMessage(&msg); // prevent generating WM_CHAR -> would cause a beep on Cancel
                        DispatchMessageW(&msg);
                    }
                    if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE && findDialog != NULL)
                        findDialog->SetProcessingEscape(FALSE);
                }

                if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
                {
                    if (msg.message == WM_QUIT)
                        break;      // equivalent to the situation where GetMessage() returns FALSE
                    haveMSG = TRUE; // a message is pending; process it without calling GetMessage()
                }
                else // if the queue is empty, perform idle processing
                {
                    if (findDialog != NULL)
                        findDialog->OnEnterIdle();
                }
            }
        }

        TRACE_I("End");
    }

#ifndef CALLSTK_DISABLE
    CCallStack::ReleaseBeforeExitThread(); // before the thread exits, call-stack data must be released (we are still in the protected section used to generate our bug report)
#endif                                     // CALLSTK_DISABLE
    _endthreadex(ok ? 0 : 1);
    return ok ? 0 : 1; // dead code to keep the compiler happy
}

unsigned ThreadFindDialogMessageLoopEH(void* param)
{
#ifndef CALLSTK_DISABLE
    __try
    {
#endif // CALLSTK_DISABLE
        return ThreadFindDialogMessageLoopBody(param);
#ifndef CALLSTK_DISABLE
    }
    __except (CCallStack::HandleException(GetExceptionInformation()))
    {
        TRACE_I("Thread FindDialogMessageLoop: calling ExitProcess(1).");
        //    ExitProcess(1);
        TerminateProcess(GetCurrentProcess(), 1); // more forceful exit (ExitProcess still calls some code)
        return 1;
    }
#endif // CALLSTK_DISABLE
}

DWORD WINAPI ThreadFindDialogMessageLoop(void* param)
{
    CCallStack stack;
    return ThreadFindDialogMessageLoopEH(param);
}

BOOL OpenFindDialog(HWND hCenterAgainst, std::wstring_view initPath)
{
    CALL_STACK_MESSAGE3("OpenFindDialog(0x%p, %Iu UTF-16 units)", hCenterAgainst, initPath.size());

    HCURSOR hOldCur = SetCursor(LoadCursor(NULL, IDC_WAIT));

    CFindDialog* findDlg = NULL;
    try
    {
        findDlg = new CFindDialog(hCenterAgainst, initPath);
    }
    catch (const std::bad_alloc&)
    {
        // The allocation-failure path below restores the cursor.
    }
    if (findDlg != NULL && findDlg->IsGood())
    {
        CTFDData data;
        data.FindDialog = findDlg;

        DWORD ThreadID;
        HANDLE loop = HANDLES(CreateThread(NULL, 0, ThreadFindDialogMessageLoop, &data, 0, &ThreadID));
        if (loop == NULL)
        {
            TRACE_E("Unable to start ThreadFindDialogMessageLoop thread.");
            goto ERROR_TFD_CREATE;
        }

        WaitForSingleObject(FindDialogContinue, INFINITE); // wait until the thread starts
        if (!data.Success)
        {
            HANDLES(CloseHandle(loop));
            goto ERROR_TFD_CREATE;
        }
        AddAuxThread(loop); // add the thread among existing viewers (killed on exit)
        SetCursor(hOldCur);
        return TRUE;
    }
    else
    {
        TRACE_E(LOW_MEMORY);

    ERROR_TFD_CREATE:

        if (findDlg != NULL)
            delete findDlg;

        SetCursor(hOldCur);
        return FALSE;
    }
    SetCursor(hOldCur);
    return TRUE;
}

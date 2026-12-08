// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
// CommentsTranslationProject: TRANSLATED

#pragma once

#include "common/legacy_find_utf16_identity.h"
#include "common/legacy_find_masks.h"
#include "common/legacy_find_ignore_rules.h"
#include <atomic>
#include <vector>

// structure for adding messages to the Find Log; sent as the message parameter
// of WM_USER_ADDLOG; parameters will be copied into the log data (can be deallocated after returning)
#define FLI_INFO 0x00000000   // INFORMATION item
#define FLI_ERROR 0x00000001  // ERROR item
#define FLI_IGNORE 0x00000002 // allow the Ignore button on this item
#define FLI_DIRECTORY 0x00000004 // exact Path names a directory
struct FIND_LOG_ITEM
{
    DWORD Flags;      // FLI_xxx
    const char* Text; // message text, must not be NULL
    const wchar_t* Path; // exact UTF-16 path, may be NULL
};

#define WM_USER_ADDLOG WM_APP + 210     // add an item to the log [FIND_LOG_ITEM* item, 0]
#define WM_USER_ADDFILE WM_APP + 211    // [0, 0]
#define WM_USER_SETREADING WM_APP + 212 // [0, 0] - request to repaint the status bar ("Reading:")
#define WM_USER_BUTTONS WM_APP + 213    // call EnableButtons() yourself [HWND hButton]
#define WM_USER_FLASHICON WM_APP + 214  // after activating the find, flash the status icon

#define WM_USER_FINDFINISHED WM_APP + 215 // worker finished [search generation, 0]

extern BOOL IsNotAlpha[256];

#define ITEMNAME_TEXT_LEN MAX_PATH + MAX_PATH + 10
#define NAMED_TEXT_LEN MAX_PATH // UTF-16 units including the terminator
// A root list can contain a full-length path with escaped semicolons.
#define LOOKIN_TEXT_LEN 65536   // UTF-16 units including the terminator
#define GREP_TEXT_LEN 201        // maximum text length in the combobox; NOTE: should match FIND_TEXT_LEN
#define GREP_LINE_LEN 10000      // maximum line length for regular expressions (viewer uses a different macro)

// Length of the mapped view; must be greater than the length of a line for regexp + EOL +
// AllocationGranularity
#define VOF_VIEW_SIZE 0x2800400 // 40 MB (more is risky, virtual memory may be limited) + 1 KB (space for a reasonable text line)

// history for the Named combobox
#define FIND_NAMED_HISTORY_SIZE 30 // number of remembered strings
extern std::wstring FindNamedHistory[FIND_NAMED_HISTORY_SIZE];

// history for the LookIn combobox
#define FIND_LOOKIN_HISTORY_SIZE 30 // number of remembered strings
extern std::wstring FindLookInHistory[FIND_LOOKIN_HISTORY_SIZE];

void LoadFindTextHistory(HKEY key, const char* name, std::wstring history[], int count, int textLimit);
void SaveFindTextHistory(HKEY key, const char* name, const std::wstring history[], int count, BOOL clear);
std::vector<std::wstring> GetFindTextHistory(std::wstring history[], int count, const std::wstring* newEntry);

// history for the Containing combobox
#define FIND_GREP_HISTORY_SIZE 30 // number of remembered strings
extern char* FindGrepHistory[FIND_GREP_HISTORY_SIZE];

extern BOOL FindManageInUse; // is the Manage dialog open?

BOOL InitializeFind();
void ReleaseFind();

// clears all Find histories; if 'dataOnly' == TRUE, comboboxes of open windows are not cleared
void ClearFindHistory(BOOL dataOnly);

DWORD WINAPI GrepThreadF(void* ptr); // body of the grep thread

extern HACCEL FindDialogAccelTable;

class CFoundFilesListView;
class CFindDialog;
class CMenuPopup;
class CMenuBar;

//*********************************************************************************
//
// CSearchForData
//

struct CSearchForData
{
    std::wstring Directory;
    Salamander::LegacyFindMasks MasksGroup;
    BOOL IncludeSubDirs;

    CSearchForData(std::wstring directory, const Salamander::LegacyFindMasks& masks, BOOL includeSubDirs)
        : Directory(std::move(directory)), MasksGroup(masks), IncludeSubDirs(includeSubDirs)
    {
    }
};

int CompareLegacyFindNames(std::wstring_view a, std::wstring_view b);
bool TryFindTextToAnsi(const std::wstring& text, char* output, int capacity);
bool TryLegacyFindWorkerRoot(const std::wstring& directory, char (&path)[MAX_PATH]);

//*********************************************************************************
//
// CSearchingString
//
// synchronized buffer for the "Searching" text in the Find dialog's status bar

class CSearchingString
{
public:
    // Full Win32 extended-length path plus the localized status prefix and NUL.
    static constexpr int Capacity = 32768 + MAX_PATH + 50;

protected:
    wchar_t Buffer[Capacity];
    int BaseLen;
    BOOL Dirty;
    CRITICAL_SECTION Section;

public:
    CSearchingString();
    ~CSearchingString();

    // sets the base to which additional text is appended via Set, and sets dirty to FALSE
    void SetBase(const char* buf);
    // Append localized ACP text or an exact UTF-16 path to the status prefix.
    void Set(const char* buf);
    void Set(const wchar_t* buf);
    // Return a synchronized snapshot (capacity is measured in UTF-16 units).
    void Get(wchar_t* buf, int bufSize);

    // sets the dirty flag (is a redraw already pending?)
    void SetDirty(BOOL dirty);
    // returns TRUE if a redraw is already pending
    BOOL GetDirty();
};

//*********************************************************************************
//
// CGrepData
//

// flags for searching identical files
// at least _NAME or _SIZE must be specified
// _CONTENT can be set only when _SIZE is set as well
#define FIND_DUPLICATES_NAME 0x00000001    // same name
#define FIND_DUPLICATES_SIZE 0x00000002    // same size
#define FIND_DUPLICATES_CONTENT 0x00000004 // same content

struct CGrepData
{
    BOOL FindDuplicates; // do we search for duplicates?
    DWORD FindDupFlags;  // FIND_DUPLICATES_xxx; meaningful only if 'FindDuplicates' is TRUE
    int Refine;          // 0: search new data, 1 & 2: search within found data; 1: intersect with old data; 2: subtract from old data
    BOOL Grep;           // use grep?
    BOOL WholeWords;     // match whole words only?
    BOOL Regular;        // regular expression?
    BOOL EOL_CRLF,       // EOL handling when searching regular expressions
        EOL_CR,
        EOL_LF;
    //       EOL_NULL;              // unsupported by the regular expression parser :(

    CSearchData SearchData;
    CRegularExpression RegExp;
    // advanced search
    DWORD AttributesMask;  // mask first
    DWORD AttributesValue; // then compare
    CFilterCriteria Criteria;
    // control and data
    // Both threads may request cancellation. The flag carries no other data.
    std::atomic<bool> StopRequested{false};
    BOOL SearchStopped; // worker result, read after joining the worker
    WPARAM SearchGeneration = 0; // set before launch, carried by the worker completion
    HWND HWindow;       // window the grep thread communicates with
    TIndirectArray<CSearchForData>* Data;
    CFoundFilesListView* FoundFilesListView; // found files are loaded here
    // two criteria for updating the list view
    int FoundVisibleCount;  // number of items displayed in the list view
    DWORD FoundVisibleTick; // when it was last displayed
    BOOL NeedRefresh;       // need to refresh the display (an item was added without being shown)

    CSearchingString* SearchingText;  // synchronized "Searching" text in the Find status bar
    CSearchingString* SearchingText2; // [optional] second text on the right; used for "Total: 35%"
};

//*********************************************************************************
//
// CFindOptionsItem
//

class CFindOptionsItem
{
public:
    // Internal
    char ItemName[ITEMNAME_TEXT_LEN];

    CFilterCriteria Criteria;

    // Find dialog
    int SubDirectories;
    int WholeWords;
    int CaseSensitive;
    int HexMode;
    int RegularExpresions;

    BOOL AutoLoad;

    std::wstring NamedText;
    std::wstring LookInText;
    char GrepText[GREP_TEXT_LEN];

public:
    CFindOptionsItem();
    CFindOptionsItem& operator=(const CFindOptionsItem& s);

    // builds name of the item (ItemName) based on NamedText and LookInText
    void BuildItemName();

    // WARNING: saving is optimized; only changed values are stored. The key has to be cleared first, before saving.
    BOOL Save(HKEY hKey);                   // saves the item
    BOOL Load(HKEY hKey, DWORD cfgVersion); // loads the item
};

//*********************************************************************************
//
// CFindOptions
//

class CFindOptions
{
protected:
    TIndirectArray<CFindOptionsItem> Items;

public:
    CFindOptions();

    BOOL Save(HKEY hKey);                   // saves the entire array
    BOOL Load(HKEY hKey, DWORD cfgVersion); // loads the entire array

    BOOL Load(CFindOptions& source);

    int GetCount() { return Items.Count; }
    BOOL Add(CFindOptionsItem* item);
    CFindOptionsItem* At(int i) { return Items[i]; }
    void Delete(int i) { Items.Delete(i); }

    // clears previous inserted items and fills in the new ones
    void InitMenu(CMenuPopup* popup, BOOL enabled, int originalCount);
};

//*********************************************************************************
//
// CFindIgnore
//

enum CFindIgnoreItemType
{
    fiitUnknow,
    fiitFull,     // Full path including root: 'C:\' 'D:\TMP\' \\server\share\'
    fiitRooted,   // Path starting in any root
    fiitRelative, // Path without a root: 'aaa' 'aaa\bbbb\ccc'
};

class CFindIgnoreItem
{
public:
    BOOL Enabled;
    std::wstring Path;

    // the following data are not saved; they are initialized in Prepare()
    CFindIgnoreItemType Type;
    std::wstring PreparedPath;

public:
    CFindIgnoreItem();
};

// A private editor list or the compiled rules for one search root.
class CFindIgnore
{
    TIndirectArray<CFindIgnoreItem> Items;

    BOOL Prepare(const Salamander::WideLegacyFindIgnoreRules& rules, DWORD& error);

public:
    CFindIgnore();

    BOOL LoadPublishedRules();
    BOOL CopyRules(Salamander::WideLegacyFindIgnoreRules& rules);
    BOOL PreparePublishedRules(DWORD& error);

    // The full path must have a trailing slash.
    BOOL Contains(std::wstring_view path, size_t startPathLen);

protected:
    void Reset(); // clears existing items and adds default values

    int GetCount() { return Items.Count; }
    BOOL Add(BOOL enabled, std::wstring_view path);
    BOOL Set(int index, BOOL enabled, std::wstring_view path);
    CFindIgnoreItem* At(int i) { return Items[i]; }
    void Delete(int i) { Items.Delete(i); }
    BOOL Move(int srcIndex, int dstIndex);

    friend class CFindIgnoreDialog;
};

BOOL SaveFindIgnoreRules(HKEY hKey);
BOOL LoadFindIgnoreRules(HKEY hKey, DWORD cfgVersion);
BOOL AddFindIgnoreRule(std::wstring_view path);
BOOL IsFindIgnorePathValid(std::wstring_view path);
void PublishFindIgnoreRules(Salamander::WideLegacyFindIgnoreRules rules);

//*********************************************************************************
//
// CFindAdvancedDialog
//
/*
class CFindAdvancedDialog: public CCommonDialog
{
  public:
    BOOL             SetDateAndTime;
    CFindOptionsItem *Data;

  public:
    CFindAdvancedDialog(CFindOptionsItem *data);

    int Execute();
    virtual void Validate(CTransferInfo &ti);
    virtual void Transfer(CTransferInfo &ti);
    void EnableControls();   // handles disabling/enabling operations
    void LoadTime();

  protected:
    virtual INT_PTR DialogProc(UINT uMsg, WPARAM wParam, LPARAM lParam);
};
*/
//*********************************************************************************
//
// CFindManageDialog
//

class CFindManageDialog : public CCommonDialog
{
protected:
    CEditListBox* EditLB;
    CFindOptions* FO;
    const CFindOptionsItem* CurrenOptionsItem;

public:
    CFindManageDialog(HWND hParent, const CFindOptionsItem* currenOptionsItem);
    ~CFindManageDialog();

    virtual void Transfer(CTransferInfo& ti);
    void LoadControls();

    BOOL IsGood() { return FO != NULL; }

protected:
    virtual INT_PTR DialogProc(UINT uMsg, WPARAM wParam, LPARAM lParam);
};

//*********************************************************************************
//
// CFindIgnoreDialog
//

class CFindIgnoreDialog : public CCommonDialog
{
protected:
    CEditListBox* EditLB;
    CFindIgnore* IgnoreList; // our working copy of the data
    Salamander::WideLegacyFindIgnoreRules PendingRules; // validated before publication
    BOOL DisableNotification;
    HICON HChecked;
    HICON HUnchecked;

public:
    explicit CFindIgnoreDialog(HWND hParent);
    ~CFindIgnoreDialog();

    virtual void Transfer(CTransferInfo& ti);
    virtual void Validate(CTransferInfo& ti);

    BOOL IsGood() { return IgnoreList != NULL; }

protected:
    virtual INT_PTR DialogProc(UINT uMsg, WPARAM wParam, LPARAM lParam);
    void FillList();
};

//****************************************************************************
//
// CFindDuplicatesDialog
//

class CFindDuplicatesDialog : public CCommonDialog
{
public:
    // the settings will be remembered for the duration of Salamander's run
    static BOOL SameName;
    static BOOL SameSize;
    static BOOL SameContent;

public:
    CFindDuplicatesDialog(HWND hParent);

    virtual void Validate(CTransferInfo& ti);
    virtual void Transfer(CTransferInfo& ti);

protected:
    virtual INT_PTR DialogProc(UINT uMsg, WPARAM wParam, LPARAM lParam);

    void EnableControls(); // handles disabling/enabling operations
};

//*********************************************************************************
//
// CFindLog
//
// Used for storing errors that occurred during the search.
//

struct CFindLogItem
{
    DWORD Flags;
    char* Text;
    wchar_t* Path; // malloc-owned; TDirectArray requires relocatable elements
};

class CFindLog
{
protected:
    TDirectArray<CFindLogItem> Items;
    int SkippedErrors; // number of errors that were not stored
    int ErrorCount;
    int InfoCount;

public:
    CFindLog();
    ~CFindLog();

    void Clean(); // releases all held items

    BOOL Add(DWORD flags, const char* text, const wchar_t* path);
    int GetCount() { return Items.Count; }
    int GetSkippedCount() { return SkippedErrors; }
    const CFindLogItem* Get(int index);
    int GetErrorCount() { return ErrorCount; }
    int GetInfoCount() { return InfoCount; }
};

//*********************************************************************************
//
// CFindLogDialog
//
// Used to display errors that occurred during the search.
//

class CFindLogDialog : public CCommonDialog
{
protected:
    CFindLog* Log;
    HWND HListView;

public:
    CFindLogDialog(HWND hParent, CFindLog* log);

    virtual void Transfer(CTransferInfo& ti);

protected:
    INT_PTR DialogProc(UINT uMsg, WPARAM wParam, LPARAM lParam);

    void OnFocusFile();
    void OnIgnore();
    void EnableControls();
    const CFindLogItem* GetSelectedItem();
};

//*********************************************************************************
//
// CFoundFilesData
// CFoundFilesListView
//

#define MD5_DIGEST_SIZE 16

struct CMD5Digest
{
    BYTE Digest[MD5_DIGEST_SIZE];
};

struct CFoundFilesData
{
    char* Name;
    char* Path;

    // Authoritative native identity. Name and Path are optional exact ACP
    // projections for legacy actions; an empty field means no exact projection.
    Salamander::LegacyFindUtf16Identity UnicodeIdentity;

    bool TrySetUnicodeIdentity(std::u16string_view directory,
                               std::u16string_view name)
    {
        Salamander::Utf16PathError error;
        return Salamander::LegacyFindUtf16Identity::TryCreate(
            directory, name, UnicodeIdentity, error);
    }
    CQuadWord Size;
    DWORD Attr;
    FILETIME LastWrite;

    // 'Group' is used in two ways:
    // 1) while searching for duplicate files, when contents are compared,
    //    it holds a pointer to CMD5Digest with the computed MD5 of the file
    // 2) before passing duplicate search results to the ListView
    //    it contains a number connecting multiple files into an equivalent group
    DWORD_PTR Group;

    unsigned IsDir : 1; // 0 - item is a file, 1 - item is a directory
    // Selected and Focused are used only locally for StoreItemsState/RestoreItemsState
    unsigned Selected : 1; // 0 - item not selected, 1 - item selected
    unsigned Focused : 1;  // 0 - item is focused, 1 - item is not focused
    // 'Different' is used to distinguish file groups during duplicate search
    unsigned Different : 1; // 0 - item has standard white background, 1 - item uses a different one (for difference highlighting)

    CFoundFilesData()
    {
        Path = NULL;
        Name = NULL;
        Attr = 0;
        ZeroMemory(&LastWrite, sizeof(LastWrite));
        Group = 0;
        IsDir = 0;
        Selected = 0;
        Different = 0;
    }
    ~CFoundFilesData()
    {
        if (Path != NULL)
            free(Path);
        if (Name != NULL)
            free(Name);
    }
    BOOL Set(const char* path, const char* name, const CQuadWord& size, DWORD attr,
             const FILETIME* lastWrite, BOOL isDir);
    int CompareName(const CFoundFilesData& other) const;
    bool CanUseLegacyPath() const;
    bool CopyLegacyFullPath(char (&path)[MAX_PATH]) const;
    // if 'i' refers to Name or Path, returns a pointer to the corresponding variable
    // otherwise fills the buffer 'text' (must be at least 50 characters long) with the appropriate value
    // and returns a pointer to 'text'
    // 'fileNameFormat' determines formatting of names of found items
    char* GetText(int i, char* text, int fileNameFormat);
};

class CFoundFilesListView : public CWindow
{
protected:
    TIndirectArray<CFoundFilesData> Data;
    CRITICAL_SECTION DataCriticalSection; // critical section for accessing data
    CFindDialog* FindDialog;
    TIndirectArray<CFoundFilesData> DataForRefine;

public:
    int EnumFileNamesSourceUID; // UID of the source for name enumeration in viewers

public:
    CFoundFilesListView(HWND dlg, int ctrlID, CFindDialog* findDialog);
    ~CFoundFilesListView();

    virtual LRESULT WindowProc(UINT uMsg, WPARAM wParam, LPARAM lParam);

    BOOL InitColumns();

    void StoreItemsState();
    void RestoreItemsState();

    int CompareFunc(CFoundFilesData* f1, CFoundFilesData* f2, int sortBy);
    void QuickSort(int left, int right, int sortBy);
    void SortItems(int sortBy);

    void QuickSortDuplicates(int left, int right, BOOL byName);
    void FindWideViewerResult();
    int CompareDuplicatesFunc(CFoundFilesData* f1, CFoundFilesData* f2, BOOL byName);
    void SetDifferentByGroup(); // sets the Different bit based on Group so that the Different bit alternates at group boundaries

    // interface for Data
    CFoundFilesData* At(int index);
    void DestroyMembers();
    int GetCount();
    int Add(CFoundFilesData* item);
    void Delete(int index);
    BOOL IsGood();
    void ResetState();

    // moves the necessary parts from Data to DataForRefine
    // may only be called  when the search thread is not running
    BOOL TakeDataForRefine();
    void DestroyDataForRefine();
    int GetDataForRefineCount();
    CFoundFilesData* GetDataForRefine(int index);

    DWORD GetSelectedListSize();                     // returns how many bytes are needed to store all selected
                                                     // items as "c:\\bla\\bla.txt\0c:\\bla\\bla2.txt\0\0"
                                                     // if no item is selected, returns 2 (two terminators)
    BOOL GetSelectedList(char* list, DWORD maxSize); // fills the list according to GetSelectedListSize
                                                     // without exceeding maxSize

    // scans all selected files and directories and removes those that no longer exist
    // if 'forceRemove' variable is TRUE, selected items are removed without needing checks
    // 'lastFocusedIndex' indicates which index was focused before deletion started
    // 'lastFocusedItem' points to a copy of the focused item so we can try to find it again by name and path
    void CheckAndRemoveSelectedItems(BOOL forceRemove, int lastFocusedIndex, const CFoundFilesData* lastFocusedItem);
};

//****************************************************************************
//
// CFindTBHeader
//

class CToolBar;

class CFindTBHeader : public CWindow
{
protected:
    CToolBar* ToolBar;
    CToolBar* LogToolBar;
    HWND HNotifyWindow; // window to which commands are sent
    char Text[200];
    int FoundCount;
    int ErrorsCount;
    int InfosCount;
    HICON HWarningIcon;
    HICON HInfoIcon;
    HICON HEmptyIcon;
    BOOL WarningDisplayed;
    BOOL InfoDisplayed;
    int FlashIconCounter;
    BOOL StopFlash;

public:
    CFindTBHeader(HWND hDlg, int ctrlID);

    void SetNotifyWindow(HWND hWnd) { HNotifyWindow = hWnd; }

    int GetNeededHeight();

    BOOL EnableItem(DWORD position, BOOL byPosition, BOOL enabled);

    void SetFoundCount(int foundCount);
    void SetErrorsInfosCount(int errorsCount, int infosCount);

    void OnColorsChange();

    BOOL CreateLogToolbar(BOOL errors, BOOL infos);

    void StartFlashIcon();
    void StopFlashIcon();

    void SetFont();

protected:
    virtual LRESULT WindowProc(UINT uMsg, WPARAM wParam, LPARAM lParam);
};

//*********************************************************************************
//
// CFindDialog
//

enum CCopyNameToClipboardModeEnum
{
    cntcmFullName,
    cntcmName,
    cntcmFullPath,
    cntcmUNCName,
};

enum CStateOfFindCloseQueryEnum
{
    sofcqNotUsed,     // idle, nothing is happening
    sofcqSentToFind,  // request sent; the response has not arrived yet or the user has not answered "stop searching?"
    sofcqCanClose,    // the Find window can be closed
    sofcqCannotClose, // the Find window cannot be closed
};

class CComboboxEdit;
class CButton;

class CFindDialog : public CCommonDialog
{
protected:
    // data needed for laying out the dialog
    BOOL FirstWMSize;
    int VMargin; // space on the left and right between the dialog frame and controls
    int HMargin; // space below between buttons and the status bar
    int ButtonW; // button width
    int ButtonH;
    int RegExpButtonW; // size of the RegExpBrowse button
    int RegExpButtonY; // position of the RegExpBrowse button
    int MenuBarHeight; // height of the menu bar
    int StatusHeight;  // height of the status bar
    int ResultsY;      // position of the results list
    int AdvancedY;     // position of the Advanced button
    int AdvancedTextY; // position of the text after the Advanced button
    int AdvancedTextX; // X position of the text after the Advanced button
    int FindTextY;     // position of the header above the results
    int FindTextH;     // height of the header
    int CombosX;       // position of the comboboxes
    int CombosH;       // height of the comboboxes
    int BrowseY;       // position of the Browse button
    int Line2X;        // position of the separator line of Search file content
    int FindNowY;      // position of the Find now button
    int SpacerH;       // height by which the dialog shrinks or expands

    BOOL Expanded; // dialog is expanded - the SearchFileContent items are visible

    int MinDlgW; // minimal width of the Find dialog
    int MinDlgH; // minimal height

    int FileNameFormat; // how to adjust filenames after reading from disk, taken from global configuration due to synchronization issues
    BOOL SkipCharacter; // prevents a beep when Alt+Enter is pressed in Find

    // additional data
    BOOL DlgFailed;
    BOOL InitRootTooLong; // escaped initial root exceeds the Look in edit limit
    CMenuPopup* MainMenu;
    CMenuBar* MenuBar;
    HWND HStatusBar;
    HWND HProgressBar; // status bar child window shown for certain operations in a special field
    BOOL TwoParts;     // does the status bar have two text fields?
                       //    CFindAdvancedDialog FindAdvanced;
    CFoundFilesListView* FoundFilesListView;
    char FoundFilesDataTextBuffer[MAX_PATH]; // for obtaining text from CFoundFilesData::GetText
    std::wstring FoundFilesDataWideText; // storage for the owner-data notification
    CFindTBHeader* TBHeader;
    BOOL SearchInProgress;
    BOOL CanClose; // the window can be closed (we are not inside a method of this object)
    HANDLE GrepThread;
    CGrepData GrepData;
    CSearchingString SearchingText;
    CSearchingString SearchingText2;
    CComboboxEdit* EditLine;
    BOOL UpdateStatusBar;
    IContextMenu2* ContextMenu;
    CFindDialog** ZeroOnDestroy; // the pointer will be zeroed on destruction
    CButton* OKButton;

    BOOL OleInitialized;

    TIndirectArray<CSearchForData> SearchForData; // list of directories and masks that will be searched

    // a single item worked with by both the Find dialog and the Advanced dialog
    CFindOptionsItem Data;

    BOOL ProcessingEscape; // the message loop is currently handling ESCAPE -- if
                           // IDCANCEL is generated, a confirmation is shown

    CFindLog Log; // storage for errors and information

    CBitmap* CacheBitmap; // used when drawing the path

    BOOL FlashIconsOnActivation; // flash the status icons on activation

    char FindNowText[100];

public:
    CStateOfFindCloseQueryEnum StateOfFindCloseQuery; // main thread asks the Find thread whether the window can close; unsynchronized, used only during shutdown, more than enough...

public:
    CFindDialog(HWND hCenterAgainst, std::wstring_view initPath);
    ~CFindDialog();

    virtual void Validate(CTransferInfo& ti);
    virtual void Transfer(CTransferInfo& ti);

    BOOL IsGood() { return EditLine != NULL; }

    void SetZeroOnDestroy(CFindDialog** zeroOnDestroy) { ZeroOnDestroy = zeroOnDestroy; }

    BOOL GetFocusedFile(char* buffer, int bufferLen, int* viewedIndex /* can be NULL */);
    // Refuse ambiguous ANSI search results before invoking any legacy shell action.
    BOOL ValidateLegacyFindResult(const char* path, const char* name);
    BOOL ValidateSelectedLegacyFindResults();
    const char* GetName(int index);
    const char* GetPath(int index);
    void UpdateInternalViewerData();

    BOOL IsSearchInProgress() { return SearchInProgress; }

    void OnEnterIdle();

    // If the message is translated, the return value is TRUE.
    BOOL IsMenuBarMessage(CONST MSG* lpMsg);

    // allocates the appropriate data for selected items
    HGLOBAL CreateHDrop();
    HGLOBAL CreateShellIdList();

    // the main window calls this method for all Find dialogs - colors have changed
    void OnColorsChange();

    void SetProcessingEscape(BOOL value) { ProcessingEscape = value; }

    // allows processing Alt+C and other hotkeys that belong to hidden controls:
    // if the dialog is collapsed and a hidden control's hot key is pressed,
    // the dialog expands. Always returns FALSE
    BOOL ManageHiddenShortcuts(const MSG* msg);

protected:
    void GetLayoutParams();
    void LayoutControls(); // arranges controls within the dialog

    void SetTwoStatusParts(BOOL two, BOOL force = FALSE); // sets one or two status bar parts; sizes are adjusted according to the status bar length

    void SetContentVisible(BOOL visible);
    void UpdateAdvancedText();

    void LoadControls(int index); // loads the item from Items[index] into the dialog

    void StartSearch(WORD command);
    void StopSearch();
    void UpdateSearchCaption(bool showCount);

    BOOL BuildSerchForData(); // fills the SearchForData list

    void EnableControls(BOOL nextIsButton = FALSE);
    void EnableToolBar();

    void InsertDrives(HWND hEdit, BOOL network); // fills hEdit with a list of fixed drives (and network drives if requested)

    void UpdateListViewItems();

    void OnContextMenu(int x, int y);
    void OnFocusFile();
    void OnViewFile(BOOL alternate);
    void OnEditFile();
    void OnViewFileWith();
    void OnEditFileWith();
    void OnHideSelection();
    void OnHideDuplicateNames();
    void OnDelete(BOOL toRecycle);
    void OnSelectAll();
    void OnInvertSelection();
    void OnShowLog();
    void OnOpen(BOOL onlyFocused);
    void UpdateStatusText(); // if we are not in search mode, displays the count and total size of selected items

    // OLE clipboard operations

    // creates a context menu for the selected items and calls ContextMenuInvoke for the specified lpVerb
    // returns TRUE if Invoke was called, otherwise returns FALSE if something fails
    BOOL InvokeContextMenu(const char* lpVerb);

    void OnCutOrCopy(BOOL cut);
    void OnDrag(BOOL rightMouseButton);

    void OnProperties();

    void OnUserMenu();

    void OnCopyNameToClipboard(CCopyNameToClipboardModeEnum mode);

    virtual INT_PTR DialogProc(UINT uMsg, WPARAM wParam, LPARAM lParam);

    // iterates over selected list view items and tries to find a common parent directory
    // if it founds it, it copies it to the buffer and returns TRUE
    // if it does not found it or the buffer is too small, it returns FALSE
    BOOL GetCommonPrefixPath(char* buffer, int bufferMax, int& commonPrefixChars);

    BOOL InitializeOle();
    void UninitializeOle();

    BOOL CanCloseWindow();

    BOOL DoYouWantToStopSearching();

    void SetFullRowSelect(BOOL fullRow);

    friend class CFoundFilesListView;
};

class CFindDialogQueue : public CWindowQueue
{
public:
    CFindDialogQueue(const char* queueName) : CWindowQueue(queueName) {}

    void AddToArray(TDirectArray<HWND>& arr);
};

//*********************************************************************************
//
// externs
//

BOOL OpenFindDialog(HWND hCenterAgainst, std::wstring_view initPath);
#ifdef OPENSAL_ENABLE_ISOLATED_TEST_CONFIG
void SignalIsolatedFindCancellation();
#endif

extern CFindOptions FindOptions;
extern CFindDialogQueue FindDialogQueue; // list of all Find dialogs

// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#define OPERATION_BUFFER 16348 // buffer pro Copy

extern int DialogWidth;
extern int DialogHeight;
extern BOOL Maximized;

extern CRenamerOptions LastOptions;
extern std::mutex LastOptionsMutex;
extern char LastMask[MAX_GROUPMASK];
extern BOOL LastSubdirs;
extern BOOL LastRemoveSourcePath;

extern LOGFONT ManualModeLogFont;
extern BOOL UseCustomFont;
extern BOOL ConfirmESCClose;

extern HACCEL HAccels;

extern DWORD Silent;

struct CRenameScriptEntry;

struct CUndoStackEntry
{
    WCHAR* Source;
    WCHAR* Target;
    CSourceFile* RenamedFile;
    unsigned int IsDir : 1;
    unsigned int Blocks : 1;
    unsigned int CycleMove : 1;   // physical cycle step: never overwrite
    unsigned int CycleStage : 1;  // original name -> temporary name
    unsigned int Intermediate : 1; // undo returns to temporary name, not original
    unsigned int Independent : 1; // for path components so the undo operation can be reattached
                                  // later
    CUndoStackEntry(const WCHAR* source, const WCHAR* target, CSourceFile* renamedFile,
                    BOOL isDir, BOOL blocks);
    ~CUndoStackEntry();
};

class CRenamerDialog : public CDialog
{
protected:
    CRenamerDialog** ZeroOnDestroy; // the pointer value will be cleared during destruction
    int MinDlgW, MinDlgH;
    int MenuDY;
    int RenameRX, RenameY;
    int CombosLX, CombosRX, CombosDY;
    int ArrowRX;
    int NameArrowY;
    int SearchArrowY;
    int ReplaceArrowY;
    int RuleRX, RuleDY;
    int NameRuleLX;
    int ReplaceRuleLX;
    int CaseRuleLX;
    int ManualDY, ManualLX;
    int CountRX, CountY;
    int PreviewY;
    HFONT ManualModeHFont;
    CSalamanderMaskGroup* SalMaskGroup;
    Salamander::LegacyFindMasks WideMasks;
    RenamerWide::DirectoryTraversal Traversal;
    const SalamanderSdk::UnicodeMenuServicesV2* UnicodeServices = NULL;
    BOOL SkipAllLongNames;
    BOOL SkipAllBadDirs;
    HWND FocusHWnd;
    int SortBy;
    BOOL TransferDontSaveHistory;
    BOOL WaitCursor;
    BOOL CloseOnEnable;
    RenamerWide::TemporaryDirectory TempDirectory;
    std::wstring TempFile;
    RenamerWide::TextEncoding TempEncoding = RenamerWide::TextEncoding::Legacy;

    CPreviewWindow* Preview;
    CComboboxEdit *MaskEdit, *NewName, *SearchFor, *ReplaceWith;
    CNotifyEdit ManualEdit;
    CManualRenameText ManualText;
    CGUIMenuPopupAbstract* MainMenu;
    CGUIMenuBarAbstract* MenuBar;

    // options
    char DefMask[MAX_GROUPMASK]; // mask from the panel
    char Mask[MAX_GROUPMASK];
    BOOL Subdirs;
    CRenamerOptions RenamerOptions;
    BOOL ProcessRenamed, ProcessNotRenamed;
    BOOL RemoveSourcePath;
    BOOL ManualMode;

    // data for rename operation
    TIndirectArray<CSourceFile> RenamedFiles;
    TIndirectArray<CSourceFile> NotRenamedFiles;
    TIndirectArray<CSourceFile> SourceFiles;
    BOOL SourceFilesValid;
    BOOL SourceFilesNeedUpdate;
    DWORD LastUpdateTime;
    char Root[MAX_PATH];
    std::wstring RootW;
    int RootLen;

    BOOL Errors;
    CProgressDialog* Progress;
    DWORD Silent;
    BOOL SkipAllOverwrite, SkipAllMove, SkipAllDeleteErr, SkipAllBadWrite,
        SkipAllBadRead, SkipAllOpenOut, SkipAllOpenIn, SkipAllFileDir,
        SkipAllDirChangeCase, SkipAllCreateDir, SkipAllDependingNames,
        SkipAllRemoveDir;

    TIndirectArray<CUndoStackEntry> UndoStack;
    BOOL Undoing;

public:
    CRenamerDialog(HWND parent, const SalamanderSdk::UnicodeMenuSelectionV2* selection = NULL);
    const SalamanderSdk::UnicodeMenuServicesV2* GetUnicodeServices() const { return UnicodeServices; }
    BOOL HasSelection() const { return NotRenamedFiles.Count != 0; }
    ~CRenamerDialog();
    void SetZeroOnDestroy(CRenamerDialog** zeroOnDestroy)
    {
        ZeroOnDestroy = zeroOnDestroy;
    }

    BOOL Init();
    void Destroy();

    void GetDlgItemWindowRect(HWND wnd, LPRECT rect);
    void GetDlgItemWindowRect(int id, LPRECT rect);
    static BOOL CALLBACK MoveControls(HWND hwnd, LPARAM lParam);
    void GetLayoutParams();
    void LayoutControls();
    void UpdateMenuItems();
    void UpdateManualModeFont();
    void ShowControls();
    void SetWait(BOOL wait);

    void LoadSelection();
    BOOL LoadWideSelection(const SalamanderSdk::UnicodeMenuSelectionV2& selection);
    void ReloadSourceFiles();
    BOOL LoadSubdir(WCHAR* path, const WCHAR* subdir);

    BOOL ReloadManualModeEdit();

    void OnEnterIdle();
    BOOL IsMenuBarMessage(CONST MSG* lpMsg);

    void SetOptions(CRenamerOptions& options, char* mask,
                    BOOL subdirs, BOOL removeSourcePath);
    void ResetOptions(BOOL soft);
    BOOL TransferForPreview();
    virtual void Validate(CTransferInfo& ti);
    virtual void Transfer(CTransferInfo& ti);

    void Rename(BOOL validate);
    BOOL BuildScript(CRenameScriptEntry*& script, int& count,
                     BOOL validate, BOOL& somethingToDo);
    int GetManualModeNewName(CSourceFile* file, int index,
                             WCHAR* newName, WCHAR*& newPart);
    void ExecuteScript(CRenameScriptEntry* script, int count);
    BOOL MoveCycleFile(const WCHAR* source, const WCHAR* target);
    BOOL ExecuteCycleMove(CSourceFile* source, CSourceFile*& renamed,
                          const WCHAR* target, BOOL stage, BOOL blocks);
    BOOL UndoCycleMove(CUndoStackEntry* entry);
    void Undo();

    BOOL MoveFile(const WCHAR* sourceName, const WCHAR* targetName, const WCHAR* newPart,
                  BOOL overwrite, BOOL isDir, BOOL& skip);
    BOOL CheckAndCreateDirectory(WCHAR* directory, WCHAR* newPart, BOOL& skip);
    BOOL CopyFile(const WCHAR* sourceName, const WCHAR* targetName, BOOL overwrite,
                  BOOL& skip);

    BOOL ExportToTempFile();
    BOOL ImportFromTempFile();
    BOOL ExecuteCommand(const WCHAR* command);

protected:
    virtual INT_PTR DialogProc(UINT uMsg, WPARAM wParam, LPARAM lParam);
    INT_PTR DialogProcImpl(UINT uMsg, WPARAM wParam, LPARAM lParam);

    virtual void NotifDlgJustCreated();

    friend CPreviewWindow;
    friend CPluginInterface;
};

class CRenamerDialogThread : public CThread
{
    CRenamerDialog* Dialog;

public:
    CRenamerDialogThread(const SalamanderSdk::UnicodeMenuSelectionV2* selection = NULL);
    virtual ~CRenamerDialogThread()
    {
        if (Dialog)
            delete Dialog;
    }
    HANDLE Create(CThreadQueue& queue);
    virtual unsigned Body();
};

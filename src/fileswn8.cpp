// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
// CommentsTranslationProject: TRANSLATED

#include "precomp.h"
#ifdef _DEBUG
#include "common/debug_recycle_trace.h"
#endif

#include "cfgdlg.h"
#include "mainwnd.h"
#include "plugins.h"
#include "fileswnd.h"
#include "dialogs.h"
#include "snooper.h"
#include "worker.h"
#include "pack.h"
#include "mapi.h"
#include "common/legacy_disk_name_safety.h"
#include "common/legacy_find_masks.h"
#include "common/win32_unicode_panel_name.h"
#include "common/win32_unicode_file_ops.h"
#include "common/win32_unicode_clipboard_files.h"
#include "common/win32_unicode_directory_delete.h"
#include "common/win32_unicode_recycle.h"

//
// ****************************************************************************
// CFilesWindow
//

int DeleteThroughRecycleBinAux(SHFILEOPSTRUCT* fo)
{
    __try
    {
        return SHFileOperation(fo);
    }
    __except (CCallStack::HandleException(GetExceptionInformation(), 5))
    {
        FGIExceptionHasOccured++;
    }
    return 1; // != 0
}

BOOL PathContainsValidComponents(char* path, BOOL cutPath)
{
    char* s = path;
    while (*s != 0)
    {
        char* slash = strchr(s, '\\');
        if (slash == NULL)
            s += strlen(s);
        else
            s = slash;
        if (s > path && (*(s - 1) <= ' ' || *(s - 1) == '.'))
        {
            if (cutPath)
                *s = 0;
            return FALSE;
        }
        if (slash != NULL)
            s++;
    }
    return TRUE;
}

BOOL CFilesWindow::DeleteThroughRecycleBin(int* selection, int selCount, CFileData* oneFile)
{
    CALL_STACK_MESSAGE2("CFilesWindow::DeleteThroughRecycleBin(, %d,)", selCount);

    int i = 0;
    char path[MAX_PATH];
    strcpy(path, GetPath());
    SalPathAddBackslash(path, MAX_PATH);
    int pathLen = (int)strlen(path);
    // Verify that the path does not contain components ending with a space or dot;
    // this confuses the Recycle Bin and causes it to delete from a different path (it silently trims
    // those spaces or dots).
    if (!PathContainsValidComponents(path, TRUE))
    {
        char textBuf[2 * MAX_PATH + 200];
        sprintf(textBuf, LoadStr(IDS_RECYCLEBINERROR), path);
        SalMessageBox(MainWindow->HWindow, textBuf, LoadStr(IDS_ERRORTITLE), MB_OK | MB_ICONEXCLAMATION);
        return FALSE; // quick dirty bloody hack - Recycle Bin simply cannot handle names ending with a space or dot (it deletes a different name created by trimming those characters, which we definitely don't want)
    }
    CDynamicStringImp names;
    do
    {
        if (selCount > 0)
        {
            oneFile = (selection[i] < Dirs->Count) ? &Dirs->At(selection[i]) : &Files->At(selection[i] - Dirs->Count);
            i++;
        }
        if (oneFile->Name[oneFile->NameLen - 1] <= ' ' || oneFile->Name[oneFile->NameLen - 1] == '.')
        {
            char textBuf[2 * MAX_PATH + 200];
            sprintf(textBuf, LoadStr(IDS_RECYCLEBINERROR), oneFile->Name);
            SalMessageBox(MainWindow->HWindow, textBuf, LoadStr(IDS_ERRORTITLE), MB_OK | MB_ICONEXCLAMATION);
            return FALSE; // quick dirty bloody hack - Recycle Bin simply cannot handle names ending with a space or dot (it deletes a different name created by trimming those characters, which we definitely do not want)
        }
        // oneFile points to the selected item or the caret item in the filebox
        if (!names.Add(path, pathLen) ||
            !names.Add(oneFile->Name, oneFile->NameLen + 1))
            return FALSE;
    } while (i < selCount);
    if (!names.Add("\0", 2))
        return FALSE; // two zeros for the case of an empty list ("always false")

    SetCurrentDirectory(GetPath()); // for faster operation

    CShellExecuteWnd shellExecuteWnd;
    SHFILEOPSTRUCT fo;
    fo.hwnd = shellExecuteWnd.Create(MainWindow->HWindow, "SEW: CFilesWindow::DeleteThroughRecycleBin");
    fo.wFunc = FO_DELETE;
    fo.pFrom = names.Text;
    fo.pTo = NULL;
    fo.fFlags = FOF_ALLOWUNDO;
    fo.fAnyOperationsAborted = FALSE;
    fo.hNameMappings = NULL;
    fo.lpszProgressTitle = "";
    // Perform the actual deletion; unfortunately, it sometimes crashes.
    CALL_STACK_MESSAGE1("CFilesWindow::DeleteThroughRecycleBin::SHFileOperation");
    BOOL ret = DeleteThroughRecycleBinAux(&fo) == 0;
    SetCurrentDirectoryToSystem();

    return FALSE; /*ret && !fo.fAnyOperationsAborted*/
    ;             // for now, we simply keep the selection, the return value does not work
}

void PluginFSConvertPathToExternal(char* path)
{
    char fsName[MAX_PATH];
    char* fsUserPart;
    int index;
    int fsNameIndex;
    if (IsPluginFSPath(path, fsName, (const char**)&fsUserPart) &&
        Plugins.IsPluginFS(fsName, index, fsNameIndex))
    {
        CPluginData* plugin = Plugins.Get(index);
        if (plugin != NULL && plugin->InitDLL(MainWindow->HWindow, FALSE, TRUE, FALSE)) // the plugin may not be loaded yet; load it if necessary
            plugin->GetPluginInterfaceForFS()->ConvertPathToExternal(fsName, fsNameIndex, fsUserPart);
    }
}

// A uniquely identified Unicode F8 file follows the existing Recycle Bin
// policy. Permanent removal requires an explicit confirmation and deletes
// only the file identity observed before that confirmation.
BOOL CFilesWindow::TryUnicodeSingleFileDelete()
{
    if (!Is(ptDisk))
        return FALSE;

    const BOOL invertRecycleBin = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    const int recycleMode = invertRecycleBin
        ? (Configuration.UseRecycleBin == 0 ? 1 : 0)
        : Configuration.UseRecycleBin;
    if (recycleMode == 2)
        return FALSE; // Per-file RecycleMasks require the original policy engine.
    if (recycleMode == 1 && GetPathDriveType() != DRIVE_FIXED)
        return FALSE; // Never downgrade a requested recycle to permanent deletion.
    const bool recycle = recycleMode == 1;

    if (CheckPath(TRUE) != ERROR_SUCCESS)
        return TRUE; // The panel may change during CheckPath; never fall back

    const int selected = GetSelCount();
    if (selected > 1)
        return FALSE;
    int index = GetCaretIndex();
    if (selected == 1 && GetSelItems(1, &index) != 1)
        return FALSE;
    if (index < Dirs->Count || index >= Dirs->Count + Files->Count)
        return FALSE;

    const CFileData& entry = Files->At(index - Dirs->Count);
    if ((entry.Attr & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0)
        return FALSE;

    const std::string alias(entry.Name);
    std::wstring originalName;
    const bool longEntry = HasLongDiskPath() ||
        !Salamander::IsExactAnsiName(GetPath(), GetDiskPathW().c_str()) ||
        Salamander::ExceedsLegacyDiskPathLimit(strlen(GetPath()), entry.NameLen, MAX_PATH);
    if (longEntry ? !UnicodeDiskNames.TryGetRow(entry.Name, originalName)
                  : !UnicodeDiskNames.TryGetLossy(alias.c_str(), originalName))
        return FALSE; // ambiguous or missing identity

    const std::string panelPath(GetPath());
    const std::wstring directory = GetDiskPathW();
    if (directory.empty())
        return FALSE;

    Salamander::Utf16PathError validationError;
    Salamander::Utf16DiskPath ownedDirectory, source;
    Salamander::Utf16FileName component;
    if (!Salamander::Utf16DiskPath::TryCreateAbsolute(
            std::u16string(directory.begin(), directory.end()),
            ownedDirectory, validationError) ||
        !Salamander::Utf16FileName::TryCreate(
            std::u16string(originalName.begin(), originalName.end()),
            component, validationError) ||
        !ownedDirectory.TryAppend(component, source, validationError))
        return FALSE;

    DWORD enumerationError = ERROR_SUCCESS;
    std::wstring resolvedName;
    if (Salamander::ResolveUnicodePanelFileName(
            directory.c_str(), alias.c_str(), resolvedName, enumerationError) !=
            Salamander::UnicodePanelNameResult::Unique ||
        resolvedName != originalName)
        return FALSE;

    // Capture the exact file identity BEFORE the modal dialog. After a
    // confirmation only that file may be deleted, even if the pathname
    // was replaced in the meantime. Recycle Bin calls remain shell-owned.
    BY_HANDLE_FILE_INFORMATION originalInfo{};
    if (!recycle)
    {
        std::wstring extended;
        DWORD identityError = ERROR_SUCCESS;
        if (!Salamander::UnicodeFileOperationsDetail::TryGetExtendedPath(
                source, extended, identityError))
            return FALSE;
        const HANDLE handle = CreateFileW(
            extended.c_str(), FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        if (handle == INVALID_HANDLE_VALUE)
            return FALSE;
        const bool identified = GetFileInformationByHandle(handle, &originalInfo) != FALSE;
        CloseHandle(handle);
        if (!identified || !Salamander::UnicodeFileOperationsDetail::HasRegularFileIdentity(originalInfo))
            return FALSE;
    }

    const std::wstring prompt = recycle
        ? L"Move this Unicode file to the Windows Recycle Bin?\n\n" +
          originalName + L"\n\nThe Windows shell may warn if recycling is "
          L"unavailable. Cancel that warning to avoid permanent deletion."
        : L"Permanently delete this Unicode file?\n\n" + originalName +
          L"\n\nThis action cannot be undone.";
    const wchar_t* title = recycle ? L"Recycle Unicode file" : L"Delete Unicode file";
    if (MessageBoxW(HWindow, prompt.c_str(), title,
                    MB_OKCANCEL | MB_ICONWARNING) != IDOK)
        return TRUE;

    if (panelPath != GetPath())
        return TRUE;
    resolvedName.clear();
    if (Salamander::ResolveUnicodePanelFileName(
            directory.c_str(), alias.c_str(), resolvedName, enumerationError) !=
            Salamander::UnicodePanelNameResult::Unique ||
        resolvedName != originalName)
    {
        MessageBoxW(HWindow, L"The Unicode identity changed or became ambiguous. "
                    L"No file operation was started.", title,
                    MB_OK | MB_ICONWARNING);
        return TRUE;
    }

    BeginSuspendMode();
    BeginStopRefresh();
    HRESULT recycleError = S_OK;
    DWORD deleteError = ERROR_SUCCESS;
    const bool succeeded = recycle
        ? Salamander::TryRecycleUnicodeFile(
              source, MainWindow->HWindow, recycleError)
        : Salamander::TryDeleteUnicodeFileWithIdentity(
              source, originalInfo, deleteError);
#ifdef _DEBUG
    if (recycle)
        Salamander::TraceRecyclePanel("file-shell-return", HWindow, strlen(GetPath()), GetDiskPathW().size(),
                                     static_cast<DWORD>(recycleError), static_cast<DWORD>(succeeded));
#endif
    EndStopRefresh();
#ifdef _DEBUG
    if (recycle)
        Salamander::TraceRecyclePanel("file-end-stop-refresh", HWindow, strlen(GetPath()), GetDiskPathW().size(),
                                     static_cast<DWORD>(panelPath == GetPath()), static_cast<DWORD>(directory == GetDiskPathW()));
#endif
    EndSuspendMode();
#ifdef _DEBUG
    if (recycle)
        Salamander::TraceRecyclePanel("file-end-suspend", HWindow, strlen(GetPath()), GetDiskPathW().size(),
                                     static_cast<DWORD>(panelPath == GetPath()), static_cast<DWORD>(directory == GetDiskPathW()));
#endif

    if (!succeeded)
    {
        wchar_t message[220];
        if (recycle)
            swprintf_s(message, _countof(message),
                       L"Windows could not recycle the Unicode file "
                       L"(HRESULT 0x%08lX). Check whether it still exists.",
                       static_cast<unsigned long>(recycleError));
        else
            swprintf_s(message, _countof(message),
                       L"Permanent Unicode deletion failed (Win32 %lu). "
                       L"If the file identity changed, nothing was deleted.",
                       deleteError);
        MessageBoxW(HWindow, message, title, MB_OK | MB_ICONWARNING);
        return TRUE;
    }

#ifdef _DEBUG
    if (recycle)
        Salamander::TraceRecyclePanel("file-post-notification", HWindow, strlen(GetPath()), GetDiskPathW().size(),
                                     static_cast<DWORD>(panelPath == GetPath()), 0);
#endif
    MainWindow->PostChangeOnPathNotification(panelPath.c_str(), FALSE);
    return TRUE;
}

// Capture the original transfer options before any modal confirmation.
// The saved mask text still belongs to the existing ACP configuration;
// compile it once and match the actual UTF-16 leaf, never its panel alias.
// The same advanced attribute/size/time predicate as BuildScriptMain is used.
class UnicodeTransferCriteria
{
    Salamander::LegacyFindMasks WideMasks;

public:
    CCriteriaData Options;

    bool Prepare(HWND window, const wchar_t* title)
    try
    {
        if (const CCriteriaData* saved = CopyMoveOptions.Get())
            Options = *saved;
        if (Options.UseMasks &&
            !WideMasks.PrepareAnsiGroup(Options.Masks.GetMasksString(),
                                        Options.Masks.GetExtendedMode() != FALSE))
        {
            MessageBoxW(window, L"The saved transfer mask group is invalid. No files were changed.",
                        title, MB_OK | MB_ICONWARNING);
            return false;
        }
        if (Options.UseAdvanced)
            Options.Advanced.PrepareForTest();
        return true;
    }
    catch (const std::bad_alloc&)
    {
        MessageBoxW(window, GetErrorTextW(ERROR_NOT_ENOUGH_MEMORY), title, MB_OK | MB_ICONWARNING);
        return false;
    }

    bool Matches(std::wstring_view name, const WIN32_FILE_ATTRIBUTE_DATA& attributes)
    {
        if (Options.UseMasks && !WideMasks.Matches(name))
            return false;
        if (Options.UseAdvanced)
        {
            const CQuadWord size(attributes.nFileSizeLow, attributes.nFileSizeHigh);
            return Options.Advanced.Test(attributes.dwFileAttributes, &size,
                                         &attributes.ftLastWriteTime) != FALSE;
        }
        return true;
    }
};

static bool SavedUnicodeCopyRequiresWorker(const CCriteriaData& criteria)
{
    return criteria.CopyAttrs || criteria.CopySecurity || criteria.IgnoreADS || criteria.StartOnIdle ||
           (criteria.UseSpeedLimit && criteria.SpeedLimit != 0);
}

// Keep the original confirmation for a destination without persistent
// ACLs. A failed volume query is not proof that ACLs are supported.
static bool ConfirmUnicodeCopySecurity(HWND window, const std::wstring& directory,
                                       bool& copySecurity)
{
    if (!copySecurity)
        return true;

    HANDLE handle = CreateFileW(directory.c_str(), 0,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
        OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (handle == INVALID_HANDLE_VALUE)
    {
        const DWORD error = GetLastError();
        MessageBoxW(window, GetErrorTextW(error), L"Unicode copy", MB_OK | MB_ICONWARNING);
        return false;
    }

    BY_HANDLE_FILE_INFORMATION information{};
    DWORD flags = 0;
    DWORD error = ERROR_SUCCESS;
    if (!GetFileInformationByHandle(handle, &information))
        error = GetLastError();
    else if ((information.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
             (information.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
        error = ERROR_REPARSE_TAG_INVALID;
    else if (!GetVolumeInformationByHandleW(handle, NULL, 0, NULL, NULL, &flags, NULL, 0))
        error = GetLastError();
    CloseHandle(handle);
    if (error != ERROR_SUCCESS)
    {
        MessageBoxW(window, GetErrorTextW(error), L"Unicode copy", MB_OK | MB_ICONWARNING);
        return false;
    }

    if ((flags & FS_PERSISTENT_ACLS) == 0)
    {
        const int result = SalMessageBox(window, LoadStr(IDS_ACLNOTSUPPORTEDONTGTPATH),
            LoadStr(IDS_QUESTION), MB_YESNO | MB_ICONQUESTION | MSGBOXEX_ESCAPEENABLED);
        if (result != IDYES)
            return false;
        // The user explicitly accepted copying without persistent ACLs.
        copySecurity = false;
    }
    return true;
}

// Handles a small, explicitly selected set of regular files without ever
// passing an ACP alias to the legacy transfer engine. The entire selection
// and all destinations are preflighted before any filesystem change.
// Win32 errors can still produce a *reported* partial batch; no unsafe
// rollback deletes user files after an external race.
BOOL CFilesWindow::TryUnicodeMultiFileTransfer(CActionType type, CFilesWindow* target)
{
    if ((type != atCopy && type != atMove) ||
        !Is(ptDisk) || target == NULL || !target->Is(ptDisk))
        return FALSE;

    const int selectedCount = GetSelCount();
    constexpr int MaxSynchronousItems = 16;
    constexpr ULONGLONG MaxSynchronousBytes = 16ULL * 1024 * 1024;
    if (selectedCount < 2)
        return FALSE;
    bool useWorker = false;

    std::vector<int> indexes(static_cast<std::size_t>(selectedCount));
    if (GetSelItems(selectedCount, indexes.data()) != selectedCount)
        return FALSE;

    const std::string sourcePanelPath(GetPath());
    const std::string targetPanelPath(target->GetPath());
    const std::wstring sourceDirectory = GetDiskPathW();
    const std::wstring targetDirectory = target->GetDiskPathW();
    if (sourceDirectory.empty() || targetDirectory.empty())
        return FALSE;

    Salamander::Utf16PathError validationError;
    Salamander::Utf16DiskPath sourceDir, targetDir;
    if (!Salamander::Utf16DiskPath::TryCreateAbsolute(
            std::u16string(sourceDirectory.begin(), sourceDirectory.end()),
            sourceDir, validationError) ||
        !Salamander::Utf16DiskPath::TryCreateAbsolute(
            std::u16string(targetDirectory.begin(), targetDirectory.end()),
            targetDir, validationError))
        return FALSE;

    DWORD error = ERROR_SUCCESS;
    std::wstring targetDirectoryExtended;
    if (!Salamander::UnicodeFileOperationsDetail::TryGetExtendedPath(
            targetDir, targetDirectoryExtended, error))
        return FALSE;
    const DWORD targetAttributes =
        GetFileAttributesW(targetDirectoryExtended.c_str());
    if (targetAttributes == INVALID_FILE_ATTRIBUTES ||
        (targetAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
        (targetAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
        return FALSE;

    UnicodeTransferCriteria filters;
    if (!filters.Prepare(HWindow, L"Unicode batch transfer"))
        return TRUE;
    CCriteriaData& criteria = filters.Options;

    struct Transfer
    {
        std::string alias;
        std::wstring original;
        Salamander::Utf16DiskPath source;
        Salamander::Utf16DiskPath destination;
        std::wstring sourceExtended;
        std::wstring targetExtended;
        WIN32_FILE_ATTRIBUTE_DATA attributes{};
        BY_HANDLE_FILE_INFORMATION sourceIdentity{};
    };
    std::vector<Transfer> transfers;
    transfers.reserve(static_cast<std::size_t>(selectedCount));
    ULONGLONG totalBytes = 0;

    // A single directory identity snapshot resolves all selected aliases.
    // Rebuild it once after the modal confirmation rather than repeatedly
    // enumerating the entire source directory for each selected row.
    Salamander::UnicodePanelNameCache sourceNames;
    if (!sourceNames.Load(sourceDirectory.c_str(), error))
        return FALSE;

    for (const int index : indexes)
    {
        if (index < Dirs->Count || index >= Dirs->Count + Files->Count)
            return FALSE; // no "..", folders or non-file rows

        const CFileData& entry = Files->At(index - Dirs->Count);
        if ((entry.Attr & (FILE_ATTRIBUTE_DIRECTORY |
                           FILE_ATTRIBUTE_REPARSE_POINT)) != 0)
            return FALSE;

        Transfer item;
        item.alias.assign(entry.Name);
        if (!UnicodeDiskNames.TryGetRow(entry.Name, item.original))
            return FALSE;

        // Keep ambiguous ACP aliases guarded until every destructive entry
        // point uses independent per-row identity, not just F5/F6.
        if (UnicodeDiskNames.IsUnsafeAnsiName(entry.Name))
        {
            std::wstring uniqueAlias;
            if (!UnicodeDiskNames.TryGetLossy(entry.Name, uniqueAlias) ||
                uniqueAlias != item.original)
                return FALSE;
        }

        Salamander::Utf16FileName filename;
        if (!Salamander::Utf16FileName::TryCreate(
                std::u16string(item.original.begin(), item.original.end()),
                filename, validationError) ||
            !sourceDir.TryAppend(filename, item.source, validationError) ||
            !targetDir.TryAppend(filename, item.destination, validationError) ||
            !Salamander::UnicodeFileOperationsDetail::TryGetExtendedPath(
                item.source, item.sourceExtended, error) ||
            !Salamander::UnicodeFileOperationsDetail::TryGetExtendedPath(
                item.destination, item.targetExtended, error))
            return FALSE;

        std::wstring resolvedName;
        if (!sourceNames.TryGet(item.alias.c_str(), resolvedName) ||
            resolvedName != item.original)
            return FALSE;

        WIN32_FILE_ATTRIBUTE_DATA attributes = {};
        if (!GetFileAttributesExW(item.sourceExtended.c_str(),
                                 GetFileExInfoStandard, &attributes) ||
            (attributes.dwFileAttributes &
                (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0 ||
            !Salamander::TryReadUnicodeRegularFileIdentity(
                item.source, item.sourceIdentity, error))
            return FALSE;

        if (!filters.Matches(item.original, attributes))
            continue;

        const ULONGLONG bytes =
            (static_cast<ULONGLONG>(attributes.nFileSizeHigh) << 32) |
            attributes.nFileSizeLow;
        if (!useWorker)
        {
            if (transfers.size() >= MaxSynchronousItems || bytes > MaxSynchronousBytes - totalBytes)
                useWorker = true;
            else
                totalBytes += bytes;
        }
        item.attributes = attributes;

        const DWORD existing = GetFileAttributesW(item.targetExtended.c_str());
        if (existing != INVALID_FILE_ATTRIBUTES ||
            GetLastError() != ERROR_FILE_NOT_FOUND)
            return FALSE; // no existing target may be overwritten
        transfers.push_back(std::move(item));
    }

    if (transfers.empty())
    {
        MessageBoxW(HWindow, L"No selected files match the saved transfer filters.",
                    L"Unicode batch transfer", MB_OK | MB_ICONINFORMATION);
        return TRUE;
    }

    bool copySecurity = criteria.CopySecurity != FALSE;
    if (type == atCopy && !ConfirmUnicodeCopySecurity(HWindow, targetDirectoryExtended, copySecurity))
        return TRUE;
    const bool copyOptionsNeedWorker = type == atCopy && SavedUnicodeCopyRequiresWorker(criteria);
    const bool protectCopyTarget = copyOptionsNeedWorker && !useWorker;
    useWorker = useWorker || copyOptionsNeedWorker;

    const std::wstring prompt =
        std::wstring(type == atCopy ? L"Copy " : L"Move ") +
        std::to_wstring(transfers.size()) +
        L" selected Unicode/ASCII disk files to the other panel?\n\n" +
        L"Existing files will not be overwritten. If a later file fails, "
        L"earlier completed transfers remain and will be reported." +
        (protectCopyTarget
            ? L"\n\nThe original progress worker will handle the selection with Pause and Cancel."
            : useWorker
                ? L"\n\nThe original progress worker will handle the large selection with Pause and Cancel."
                : L"");
    if (MessageBoxW(HWindow, prompt.c_str(), L"Unicode batch transfer",
                    MB_OKCANCEL | MB_ICONQUESTION) != IDOK)
        return TRUE;

    if (sourcePanelPath != GetPath() ||
        targetPanelPath != target->GetPath())
        return TRUE;

    // A destination panel path must still refer to an ordinary directory
    // after the modal UI, rather than a newly substituted reparse point.
    const DWORD refreshedTargetAttributes =
        GetFileAttributesW(targetDirectoryExtended.c_str());
    if (refreshedTargetAttributes == INVALID_FILE_ATTRIBUTES ||
        (refreshedTargetAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
        (refreshedTargetAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
    {
        MessageBoxW(HWindow, L"The destination directory changed. "
                    L"No files were transferred.",
                    L"Unicode batch transfer", MB_OK | MB_ICONWARNING);
        return TRUE;
    }

    // Re-enumerate once after confirmation. If the directory changed,
    // reject the entire batch without performing a partial preflight.
    if (!sourceNames.Load(sourceDirectory.c_str(), error))
    {
        MessageBoxW(HWindow, L"Source identities are no longer available. "
                    L"No files were transferred.", L"Unicode batch transfer",
                    MB_OK | MB_ICONWARNING);
        return TRUE;
    }

    // All entries are checked again after the modal confirmation. A failed
    // preflight never starts any transfer and never falls through to ANSI.
    ULONGLONG recheckedTotalBytes = 0;
    for (Transfer& item : transfers)
    {
        std::wstring resolvedName;
        if (!sourceNames.TryGet(item.alias.c_str(), resolvedName) ||
            resolvedName != item.original)
        {
            MessageBoxW(HWindow, L"A selected Unicode identity changed. "
                        L"No files were transferred.",
                        L"Unicode batch transfer", MB_OK | MB_ICONWARNING);
            return TRUE;
        }

        WIN32_FILE_ATTRIBUTE_DATA attributes = {};
        BY_HANDLE_FILE_INFORMATION currentIdentity{};
        if (!GetFileAttributesExW(item.sourceExtended.c_str(),
                                 GetFileExInfoStandard, &attributes) ||
            (attributes.dwFileAttributes &
                (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0 ||
            !Salamander::TryReadUnicodeRegularFileIdentity(
                item.source, currentIdentity, error) ||
            !Salamander::UnicodeFileOperationsDetail::IsSameRegularFile(
                item.sourceIdentity, currentIdentity))
        {
            MessageBoxW(HWindow, L"A source file disappeared or changed identity. "
                        L"No files were transferred.",
                        L"Unicode batch transfer", MB_OK | MB_ICONWARNING);
            return TRUE;
        }
        if (!filters.Matches(item.original, attributes))
        {
            MessageBoxW(HWindow, L"A selected file no longer matches the saved transfer filters. "
                        L"No files were transferred.", L"Unicode batch transfer", MB_OK | MB_ICONWARNING);
            return TRUE;
        }
        const ULONGLONG checkedBytes =
            (static_cast<ULONGLONG>(attributes.nFileSizeHigh) << 32) |
            attributes.nFileSizeLow;
        if (!useWorker)
        {
            if (checkedBytes > MaxSynchronousBytes - recheckedTotalBytes)
            {
                MessageBoxW(HWindow, L"The selected Unicode files grew beyond "
                            L"the synchronous transfer limit. No files were transferred.",
                            L"Unicode batch transfer", MB_OK | MB_ICONWARNING);
                return TRUE;
            }
            recheckedTotalBytes += checkedBytes;
        }
        item.attributes = attributes;

        const DWORD existing = GetFileAttributesW(item.targetExtended.c_str());
        if (existing != INVALID_FILE_ATTRIBUTES ||
            GetLastError() != ERROR_FILE_NOT_FOUND)
        {
            MessageBoxW(HWindow, L"A Unicode destination now exists or "
                        L"cannot be inspected. No files were transferred.",
                        L"Unicode batch transfer", MB_OK | MB_ICONWARNING);
            return TRUE;
        }
    }

    if (useWorker)
    {
        // The UI confirmation and complete name/collision preflight have
        // already succeeded. Only owned UTF-16 entries are enqueued.
        // Their source identities are revalidated when opened by the worker.
        try
        {
            std::unique_ptr<COperations, decltype(&FreeScript)> script(
                new COperations(static_cast<int>(transfers.size()), 16, NULL, NULL, NULL), FreeScript);
            if (script == NULL)
                throw std::bad_alloc();
            script->CopyAttrs = criteria.CopyAttrs;
            script->CopySecurity = type == atCopy ? copySecurity : criteria.CopySecurity;
            script->OverwriteOlder = FALSE; // preflight rejects all existing targets
            script->StartOnIdle = criteria.StartOnIdle;
            if (criteria.UseSpeedLimit && criteria.SpeedLimit != 0)
                script->SetSpeedLimit(TRUE, criteria.SpeedLimit);
            script->UnicodeCopyNotificationPath = targetPanelPath;

            for (const Transfer& item : transfers)
            {
                if (!PrepareUnicodeFileCopy(
                        script.get(), item.source, item.destination,
                        item.attributes, type == atMove ? FALSE : criteria.IgnoreADS,
                        error, type == atMove,
                        &item.sourceIdentity, type == atCopy))
                {
                    MessageBoxW(HWindow, GetErrorTextW(error),
                        L"Unicode batch transfer", MB_OK | MB_ICONWARNING);
                    return TRUE;
                }
            }

            BeginSuspendMode();
            BeginStopRefresh();
            const BOOL started = StartProgressDialog(
                script.get(), LoadStr(type == atMove ? IDS_MOVE : IDS_COPY), NULL, NULL);
            if (started)
                script.release(); // worker owns the full script after starting
            EndStopRefresh();
            EndSuspendMode();
            if (!started)
                MessageBoxW(HWindow, L"Unable to start the Unicode progress worker.",
                            L"Unicode batch transfer", MB_OK | MB_ICONWARNING);
            else
            {
                SetSel(FALSE, -1, TRUE);
                PostMessage(HWindow, WM_USER_SELCHANGED, 0, 0);
            }
            return TRUE;
        }
        catch (const std::bad_alloc&)
        {
            MessageBoxW(HWindow, L"Not enough memory for the Unicode transfer script. "
                        L"No operation was started.", L"Unicode batch transfer",
                        MB_OK | MB_ICONWARNING);
            return TRUE;
        }
    }

    std::size_t completed = 0;
    bool attemptedCrossVolumeCopy = false;
    BeginSuspendMode();
    BeginStopRefresh();
    for (const Transfer& item : transfers)
    {
        bool succeeded = type == atCopy
            ? Salamander::TryCopyUnicodeFileNoOverwrite(
                item.source, item.destination, error, &item.sourceIdentity)
            : Salamander::TryMoveUnicodeFileNoOverwrite(
                item.source, item.destination, error, &item.sourceIdentity);
        if (!succeeded && type == atMove && error == ERROR_NOT_SAME_DEVICE)
        {
            // The batch was preflighted as <=16 MiB total. For a different
            // volume reuse the same identity-pinned, no-overwrite W transfer
            // used by the clipboard. A failure may leave a published copy;
            // never delete it without verifying the exact source again.
            attemptedCrossVolumeCopy = true;
            std::size_t moved = 0;
            const std::vector<BY_HANDLE_FILE_INFORMATION> expectedSources{
                item.sourceIdentity};
            succeeded = Salamander::TryTransferUnicodeClipboardFiles(
                {item.source}, targetDir, DROPEFFECT_MOVE, moved, error,
                &expectedSources) && moved == 1;
        }
        if (!succeeded)
            break;
        ++completed;
    }
    EndStopRefresh();
    EndSuspendMode();

    if (completed != 0)
    {
        if (type == atMove)
            MainWindow->PostChangeOnPathNotification(sourcePanelPath.c_str(), FALSE);
        MainWindow->PostChangeOnPathNotification(targetPanelPath.c_str(), FALSE);
    }

    if (completed != transfers.size())
    {
        wchar_t message[380];
        if (attemptedCrossVolumeCopy)
            swprintf_s(message, _countof(message),
                       L"Unicode transfer stopped after %zu of %zu files "
                       L"(Win32 error %lu). A cross-volume copy may have "
                       L"completed without source deletion. Inspect both "
                       L"locations; no existing target was overwritten.",
                       completed, transfers.size(), error);
        else
            swprintf_s(message, _countof(message),
                       L"Unicode transfer stopped after %zu of %zu files "
                       L"(Win32 error %lu). Earlier operations may have "
                       L"completed. Refresh both panels; no existing "
                       L"destination was overwritten.",
                       completed, transfers.size(), error);
        MessageBoxW(HWindow, message, L"Partial Unicode batch transfer",
                    MB_OK | MB_ICONWARNING);
    }
    return TRUE;
}

// A deliberately narrow UTF-16 write path. The full file operation engine
// remains ANSI and must never see a lossy filename.
BOOL CFilesWindow::TryUnicodeSingleFileTransfer(CActionType type, CFilesWindow* target)
{
    if ((type != atCopy && type != atMove) ||
        !Is(ptDisk) || target == NULL || !target->Is(ptDisk))
        return FALSE;

    const int selected = GetSelCount();
    if (selected > 1)
        return FALSE; // multi-selection needs transactional progress/cancellation

    int index = GetCaretIndex();
    if (selected == 1 && GetSelItems(1, &index) != 1)
        return FALSE;
    if (index < Dirs->Count || index >= Dirs->Count + Files->Count)
        return FALSE; // directories, including "..", are not supported

    const CFileData& entry = Files->At(index - Dirs->Count);
    if ((entry.Attr & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0)
        return FALSE;

    const std::string legacyAlias(entry.Name);
    std::wstring originalName;
    if (HasLongDiskPath() || target->HasLongDiskPath() ||
        !Salamander::IsExactAnsiName(GetPath(), GetDiskPathW().c_str()) ||
        !Salamander::IsExactAnsiName(target->GetPath(), target->GetDiskPathW().c_str()) ||
        Salamander::ExceedsLegacyTransferPathLimit(
            strlen(GetPath()), strlen(target->GetPath()), entry.NameLen, MAX_PATH))
    {
        // A short parent plus an ordinary, lossless ANSI name can still
        // exceed MAX_PATH. TryGetLossy deliberately rejects such names.
        if (!UnicodeDiskNames.TryGetRow(entry.Name, originalName))
            return FALSE; // never infer an overlong path from its ACP alias
    }
    else if (!UnicodeDiskNames.TryGetLossy(legacyAlias.c_str(), originalName))
        return FALSE; // missing/colliding aliases stay protected

    const std::string sourcePanelPath(GetPath());
    const std::string targetPanelPath(target->GetPath());
    const std::wstring sourceDirectory = GetDiskPathW();
    const std::wstring targetDirectory = target->GetDiskPathW();
    if (sourceDirectory.empty() || targetDirectory.empty())
        return FALSE;

    Salamander::Utf16PathError validationError;
    Salamander::Utf16DiskPath sourceDir, targetDir;
    if (!Salamander::Utf16DiskPath::TryCreateAbsolute(
            std::u16string(sourceDirectory.begin(), sourceDirectory.end()),
            sourceDir, validationError) ||
        !Salamander::Utf16DiskPath::TryCreateAbsolute(
            std::u16string(targetDirectory.begin(), targetDirectory.end()),
            targetDir, validationError))
        return FALSE;

    Salamander::Utf16FileName component;
    const std::u16string fileUnits(originalName.begin(), originalName.end());
    Salamander::Utf16DiskPath source, destination;
    if (!Salamander::Utf16FileName::TryCreate(
            fileUnits, component, validationError) ||
        !sourceDir.TryAppend(component, source, validationError) ||
        !targetDir.TryAppend(component, destination, validationError))
        return FALSE;

    // In particular, never allow same-path F6 to be misclassified as a
    // successful move; don't rely on Win32 path normalization for this.
    const std::wstring wideSourceName(source.Value().begin(), source.Value().end());
    const std::wstring wideDestinationName(
        destination.Value().begin(), destination.Value().end());
    if (CompareStringOrdinal(
            wideSourceName.c_str(), -1, wideDestinationName.c_str(), -1,
            TRUE) == CSTR_EQUAL)
        return FALSE;

    DWORD error = ERROR_SUCCESS;
    std::wstring wideSource, wideTargetDirectory;
    if (!Salamander::UnicodeFileOperationsDetail::TryGetExtendedPath(
            source, wideSource, error) ||
        !Salamander::UnicodeFileOperationsDetail::TryGetExtendedPath(
            targetDir, wideTargetDirectory, error))
        return FALSE;

    WIN32_FILE_ATTRIBUTE_DATA attributes = {};
    if (!GetFileAttributesExW(wideSource.c_str(), GetFileExInfoStandard, &attributes) ||
        (attributes.dwFileAttributes &
            (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0)
        return FALSE;
    const DWORD destinationAttributes = GetFileAttributesW(wideTargetDirectory.c_str());
    if (destinationAttributes == INVALID_FILE_ATTRIBUTES ||
        (destinationAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
        (destinationAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
        return FALSE;
    BY_HANDLE_FILE_INFORMATION sourceIdentity{};
    if (!Salamander::TryReadUnicodeRegularFileIdentity(
            source, sourceIdentity, error))
        return FALSE;

    // A synchronous operation without progress/cancel must not block the UI
    // for a large file. Larger items require the migrated async engine.
    constexpr ULONGLONG MaxSynchronousTransferBytes = 16ULL * 1024 * 1024;
    const ULONGLONG fileSize =
        (static_cast<ULONGLONG>(attributes.nFileSizeHigh) << 32) |
        attributes.nFileSizeLow;
    UnicodeTransferCriteria filters;
    if (!filters.Prepare(HWindow, L"Unicode transfer"))
        return TRUE;
    CCriteriaData& criteria = filters.Options;
    const bool useWorker = type == atCopy && fileSize > MaxSynchronousTransferBytes;
    const bool protectCopyTarget = !useWorker && type == atCopy && SavedUnicodeCopyRequiresWorker(criteria);
    const bool largeMoveMayNeedWorker =
        type == atMove && fileSize > MaxSynchronousTransferBytes;
    // A same-volume F6 move is a metadata rename, not a byte copy. The
    // no-copy-fallback W helper rejects cross-volume moves explicitly; file
    // size must not prevent a safe same-volume rename.

    std::wstring resolvedName;
    if (Salamander::ResolveUnicodePanelFileName(
            sourceDirectory.c_str(), legacyAlias.c_str(),
            resolvedName, error) != Salamander::UnicodePanelNameResult::Unique ||
        resolvedName != originalName)
        return FALSE;

    if (!filters.Matches(originalName, attributes))
    {
        MessageBoxW(HWindow, L"The selected file does not match the saved transfer filters.",
                    L"Unicode transfer", MB_OK | MB_ICONINFORMATION);
        return TRUE;
    }
    bool copySecurity = criteria.CopySecurity != FALSE;
    if (type == atCopy && !ConfirmUnicodeCopySecurity(HWindow, wideTargetDirectory, copySecurity))
        return TRUE;

    const std::wstring prompt = std::wstring(
        type == atCopy ? L"Copy the Unicode file to the other panel?\n\n" :
                         L"Move the Unicode file to the other panel?\n\n") +
        originalName + L"\n\nDestination: " + targetDirectory +
        (protectCopyTarget ? L"\n\nThe existing background copy worker will be used. "
                             L"Existing files will not be overwritten." :
         useWorker ? L"\n\nThe existing background copy worker will be used. "
                     L"Existing destinations follow your overwrite confirmation settings." :
         largeMoveMayNeedWorker
                   ? L"\n\nA cross-volume move will use the existing background worker. "
                     L"Existing destinations follow your overwrite confirmation settings."
                   : L"\n\nExisting files will not be overwritten.");
    if (MessageBoxW(HWindow, prompt.c_str(),
                    type == atCopy ? L"Unicode copy" : L"Unicode move",
                    MB_OKCANCEL | MB_ICONQUESTION) != IDOK)
        return TRUE; // cancellation is handled; never fall through to ANSI

    // Recheck both panels and original identity after the modal UI.
    if (sourcePanelPath != GetPath() || targetPanelPath != target->GetPath())
        return TRUE;
    resolvedName.clear();
    if (Salamander::ResolveUnicodePanelFileName(
            sourceDirectory.c_str(), legacyAlias.c_str(),
            resolvedName, error) != Salamander::UnicodePanelNameResult::Unique ||
        resolvedName != originalName)
    {
        MessageBoxW(HWindow, L"The Unicode filename changed or became ambiguous. "
                     L"No files were changed.", L"Unicode transfer",
                    MB_OK | MB_ICONWARNING);
        return TRUE;
    }

    // A different process may replace the selected filename while the modal
    // confirmation is open. Never act on the replacement, even if its name,
    // size and timestamps appear unchanged.
    BY_HANDLE_FILE_INFORMATION currentIdentity{};
    if (!Salamander::TryReadUnicodeRegularFileIdentity(
            source, currentIdentity, error) ||
        !Salamander::UnicodeFileOperationsDetail::IsSameRegularFile(
            sourceIdentity, currentIdentity))
    {
        MessageBoxW(HWindow, L"The selected Unicode file identity changed. "
                    L"No transfer was started.", L"Unicode transfer",
                    MB_OK | MB_ICONWARNING);
        return TRUE;
    }

    // A different process may replace a regular file with a junction,
    // symlink or larger object while the confirmation dialog is open.
    WIN32_FILE_ATTRIBUTE_DATA currentAttributes = {};
    const DWORD currentTargetAttributes = GetFileAttributesW(wideTargetDirectory.c_str());
    if (!GetFileAttributesExW(
            wideSource.c_str(), GetFileExInfoStandard, &currentAttributes) ||
        (currentAttributes.dwFileAttributes &
            (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0 ||
        currentTargetAttributes == INVALID_FILE_ATTRIBUTES ||
        (currentTargetAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
        (currentTargetAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0 ||
        (type == atCopy && !useWorker && !protectCopyTarget &&
         ((static_cast<ULONGLONG>(currentAttributes.nFileSizeHigh) << 32) |
          currentAttributes.nFileSizeLow) > MaxSynchronousTransferBytes))
    {
        MessageBoxW(HWindow, L"The source file type, size or target directory changed. "
                     L"No files were changed.", L"Unicode transfer",
                    MB_OK | MB_ICONWARNING);
        return TRUE;
    }

    if (!filters.Matches(originalName, currentAttributes))
    {
        MessageBoxW(HWindow, L"The selected file no longer matches the saved transfer filters. "
                    L"No files were changed.", L"Unicode transfer", MB_OK | MB_ICONWARNING);
        return TRUE;
    }

    const auto startWideWorker = [&]() -> BOOL
    {
        try
        {
            std::unique_ptr<COperations, decltype(&FreeScript)> script(
                new COperations(1, 1, NULL, NULL, NULL), FreeScript);
            if (script == NULL)
                throw std::bad_alloc();
            script->CopyAttrs = criteria.CopyAttrs;
            script->CopySecurity = type == atCopy ? copySecurity : criteria.CopySecurity;
            script->OverwriteOlder = !protectCopyTarget && criteria.OverwriteOlder;
            script->StartOnIdle = criteria.StartOnIdle;
            if (criteria.UseSpeedLimit && criteria.SpeedLimit != 0)
                script->SetSpeedLimit(TRUE, criteria.SpeedLimit);
            script->UnicodeCopyNotificationPath = targetPanelPath;
            if (!PrepareUnicodeFileCopy(script.get(), source, destination, currentAttributes,
                                        type == atMove ? FALSE : criteria.IgnoreADS,
                                        error, type == atMove,
                                        &sourceIdentity, protectCopyTarget))
            {
                MessageBoxW(HWindow, GetErrorTextW(error), L"Unicode copy", MB_OK | MB_ICONWARNING);
                return TRUE;
            }
            BeginSuspendMode();
            BeginStopRefresh();
            const BOOL started = StartProgressDialog(
                script.get(), LoadStr(type == atMove ? IDS_MOVE : IDS_COPY), NULL, NULL);
            if (started)
                script.release(); // the existing worker owns/frees it from here
            EndStopRefresh();
            EndSuspendMode();
            if (!started)
                MessageBoxW(HWindow, L"Unable to start the copy progress dialog and worker.",
                    L"Unicode copy", MB_OK | MB_ICONWARNING);
            else
            {
                SetSel(FALSE, -1, TRUE);
                PostMessage(HWindow, WM_USER_SELCHANGED, 0, 0);
            }
            return TRUE;
        }
        catch (const std::bad_alloc&)
        {
            MessageBoxW(HWindow, L"Not enough memory to prepare the Unicode transfer.",
                L"Unicode transfer", MB_OK | MB_ICONWARNING);
            return TRUE;
        }
    };
    if (useWorker || protectCopyTarget)
        return startWideWorker();

    // Refresh may be delayed until the operation completes. All filesystem
    // paths are owned UTF-16 values; no pointer to panel entry survives.
    BeginSuspendMode();
    BeginStopRefresh();
    bool succeeded = (type == atCopy)
        ? Salamander::TryCopyUnicodeFileNoOverwrite(
              source, destination, error, &sourceIdentity)
        : Salamander::TryMoveUnicodeFileNoOverwrite(
              source, destination, error, &sourceIdentity);
    bool crossVolumeCopyAttempted = false;
    bool crossVolumeRequiresWorker = false;
    if (!succeeded && type == atMove && error == ERROR_NOT_SAME_DEVICE)
    {
        // Reuse the existing Unicode clipboard transfer transaction instead
        // of sending an ACP alias through the old F6 engine. It pins the
        // source identity, stages the copy without overwriting, verifies the
        // destination and deletes only the original handle. A failed delete
        // may leave both files; never silently remove the published copy.
        const ULONGLONG currentBytes =
            (static_cast<ULONGLONG>(currentAttributes.nFileSizeHigh) << 32) |
            currentAttributes.nFileSizeLow;
        if (currentBytes > MaxSynchronousTransferBytes)
        {
            crossVolumeRequiresWorker = true;
            error = ERROR_FILE_TOO_LARGE; // Start the existing background worker.
        }
        else
        {
            crossVolumeCopyAttempted = true;
            std::size_t completed = 0;
            const std::vector<BY_HANDLE_FILE_INFORMATION> expectedSources{sourceIdentity};
            succeeded = Salamander::TryTransferUnicodeClipboardFiles(
                {source}, targetDir, DROPEFFECT_MOVE, completed, error,
                &expectedSources) && completed == 1;
        }
    }
    EndStopRefresh();
    EndSuspendMode();
    if (crossVolumeRequiresWorker)
        return startWideWorker();

    if (!succeeded)
    {
        wchar_t detail[320];
        if (crossVolumeCopyAttempted)
            swprintf_s(detail, _countof(detail),
                       L"Cross-volume Unicode move failed (Win32 error %lu). "
                       L"Check both locations: the published destination copy "
                       L"may exist even if verification or source deletion failed. "
                       L"No existing destination was overwritten.", error);
        else
            swprintf_s(detail, _countof(detail),
                       L"The Unicode operation failed (Win32 error %lu). "
                       L"Existing destination files were not overwritten.", error);
        MessageBoxW(HWindow, detail, L"Unicode transfer", MB_OK | MB_ICONWARNING);
        return TRUE;
    }

    if (type == atMove)
        MainWindow->PostChangeOnPathNotification(sourcePanelPath.c_str(), FALSE);
    MainWindow->PostChangeOnPathNotification(targetPanelPath.c_str(), FALSE);
    return TRUE;
}

// Handle exactly one Unicode or long-path disk directory without handing an
// ACP alias to the legacy recursive deletion engine. Preserve Recycle Bin policy;
// no failed recycle operation may silently become permanent deletion.
BOOL CFilesWindow::TryUnicodeSingleDirectoryDelete()
{
    if (!Is(ptDisk))
        return FALSE;
    const int selectedCount = GetSelCount();
    if (selectedCount > 1)
        return FALSE;
    int index = GetCaretIndex();
    if (selectedCount == 1 && GetSelItems(1, &index) != 1)
        return FALSE;
    if (index < 0 || index >= Dirs->Count)
        return FALSE;

    const CFileData& entry = Dirs->At(index);
    if (strcmp(entry.Name, "..") == 0 ||
        (entry.Attr & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
        (entry.Attr & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
        return FALSE;

    // Keep the legacy dialog for ordinary short ASCII-only trees. A short
    // selected directory can still contain Unicode or overlong descendants.
    const bool needsNativeName =
        HasLongDiskPath() ||
        !Salamander::IsExactAnsiName(GetPath(), GetDiskPathW().c_str()) ||
        UnicodeDiskNames.IsUnsafeAnsiName(entry.Name);

    const std::string alias(entry.Name);
    std::wstring originalName;
    if (!UnicodeDiskNames.TryGetRow(entry.Name, originalName))
        return FALSE; // No stable wide row identity: never use the ANSI alias.

    const std::string panelPath(GetPath());
    const std::wstring wideDirectory = GetDiskPathW();
    if (wideDirectory.empty())
        return FALSE;

    Salamander::Utf16PathError validationError;
    Salamander::Utf16DiskPath parent, source;
    Salamander::Utf16FileName component;
    if (!Salamander::Utf16DiskPath::TryCreateAbsolute(
            std::u16string(wideDirectory.begin(), wideDirectory.end()),
            parent, validationError) ||
        !Salamander::Utf16FileName::TryCreate(
            std::u16string(originalName.begin(), originalName.end()),
            component, validationError) ||
        !parent.TryAppend(component, source, validationError))
        return FALSE;

    DWORD error = ERROR_SUCCESS;
    std::wstring extended;
    if (!Salamander::UnicodeFileOperationsDetail::TryGetExtendedPath(
            source, extended, error))
        return FALSE;
    const DWORD attributes = GetFileAttributesW(extended.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES ||
        (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
        (attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
        return FALSE;

    if (!needsNativeName)
    {
        bool needsNativeTree = false;
        if (!Salamander::TryNeedsNativeUnicodeDirectoryDelete(
                source, needsNativeTree, error))
        {
            MessageBoxW(HWindow, L"Could not inspect the directory subtree "
                        L"safely. No files were changed.",
                        L"Unicode directory deletion", MB_OK | MB_ICONWARNING);
            return TRUE;
        }
        if (!needsNativeTree)
            return FALSE; // Original ANSI-safe directory and legacy dialog.
    }

    std::wstring resolvedName;
    if (Salamander::ResolveUnicodePanelFileName(
            wideDirectory.c_str(), alias.c_str(), resolvedName, error) !=
            Salamander::UnicodePanelNameResult::Unique ||
        resolvedName != originalName)
        return FALSE;

    const BOOL invertRecycleBin = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    int recycleMode = invertRecycleBin
        ? (Configuration.UseRecycleBin == 0 ? 1 : 0)
        : Configuration.UseRecycleBin;
    if (GetPathDriveType() != DRIVE_FIXED)
        recycleMode = 0;
    // Mode 2 applies the configured RecycleMasks to individual descendants.
    // An all-or-nothing directory operation must not silently reinterpret
    // those masks as permanent deletion or unconditional recycling.
    if (recycleMode == 2)
    {
        MessageBoxW(HWindow, L"Directory deletion with per-file Recycle Bin "
                    L"masks is not yet supported by the Unicode engine. "
                    L"No files were changed.", L"Unicode directory deletion",
                    MB_OK | MB_ICONWARNING);
        return TRUE;
    }
    const bool recycle = recycleMode == 1;
    BY_HANDLE_FILE_INFORMATION expectedRoot{};
    if (!recycle && !Salamander::ReadDirectoryDeleteIdentity(extended, expectedRoot, error))
    {
        MessageBoxW(HWindow, GetErrorTextW(error), L"Unicode directory deletion",
                    MB_OK | MB_ICONWARNING);
        return TRUE;
    }

    const std::wstring prompt = (recycle
        ? L"Move this directory and all its contents to the Recycle Bin?\n\n"
        : L"Permanently delete this directory and all its contents?\n\n") +
        originalName;
    if (MessageBoxW(HWindow, prompt.c_str(), L"Unicode directory deletion",
                    MB_OKCANCEL | MB_ICONWARNING) != IDOK)
        return TRUE;

    // A modal confirmation may permit background changes to the selected
    // row, its name, or the directory. Revalidate before touching disk.
    if (panelPath != GetPath())
        return TRUE;
    resolvedName.clear();
    const DWORD currentAttributes = GetFileAttributesW(extended.c_str());
    if (currentAttributes == INVALID_FILE_ATTRIBUTES ||
        (currentAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
        (currentAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0 ||
        Salamander::ResolveUnicodePanelFileName(
            wideDirectory.c_str(), alias.c_str(), resolvedName, error) !=
            Salamander::UnicodePanelNameResult::Unique ||
        resolvedName != originalName)
    {
        MessageBoxW(HWindow, L"The directory identity changed. "
                    L"No files were deleted.", L"Unicode directory deletion",
                    MB_OK | MB_ICONWARNING);
        return TRUE;
    }

    if (!recycle)
    {
        try
        {
            std::unique_ptr<COperations, decltype(&FreeScript)> script(
                new COperations(1000, 500, NULL, NULL, NULL), FreeScript);
            script->UnicodeCopyNotificationPath = panelPath;
            BeginSuspendMode();
            BeginStopRefresh();
            HWND focused = GetFocus();
            CreateSafeWaitWindow(LoadStr(IDS_ANALYSINGDIRTREEESC), NULL, 1000, TRUE,
                                 MainWindow->HWindow);
            EnableWindow(MainWindow->HWindow, FALSE);
            HCURSOR oldCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
            GetAsyncKeyState(VK_ESCAPE);
            const BOOL prepared = PrepareUnicodeDirectoryDelete(
                script.get(), extended, expectedRoot,
                []() -> bool { return UserWantsToCancelSafeWaitWindow() != FALSE; }, error);
            EnableWindow(MainWindow->HWindow, TRUE);
            DestroySafeWaitWindow();
            if (GetForegroundWindow() == MainWindow->HWindow && focused != NULL)
                SetFocus(focused);
            SetCursor(oldCursor);
            const BOOL started = prepared &&
                StartProgressDialog(script.get(), LoadStr(IDS_DELETE), NULL, NULL);
            if (started)
                script.release(); // ownership transfers to the original worker
            EndStopRefresh();
            EndSuspendMode();
            if (started)
            {
                SetSel(FALSE, -1, TRUE);
                PostMessage(HWindow, WM_USER_SELCHANGED, 0, 0);
            }
            else if (!prepared && error != ERROR_CANCELLED)
                MessageBoxW(HWindow, GetErrorTextW(error),
                            L"Unicode directory deletion", MB_OK | MB_ICONWARNING);
            else if (prepared)
                MessageBoxW(HWindow, L"Unable to start the Unicode deletion worker. No files were changed.",
                            L"Unicode directory deletion", MB_OK | MB_ICONWARNING);
        }
        catch (const std::bad_alloc&)
        {
            MessageBoxW(HWindow, L"Not enough memory for the Unicode deletion script.",
                        L"Unicode directory deletion", MB_OK | MB_ICONWARNING);
        }
        return TRUE;
    }

    BeginSuspendMode();
    BeginStopRefresh();
    HRESULT shellError = S_OK;
    const bool succeeded = Salamander::TryRecycleUnicodeDirectory(
        source, MainWindow->HWindow, shellError);
#ifdef _DEBUG
    Salamander::TraceRecyclePanel("directory-shell-return", HWindow, strlen(GetPath()), GetDiskPathW().size(),
                                 static_cast<DWORD>(shellError), static_cast<DWORD>(succeeded));
#endif
    EndStopRefresh();
#ifdef _DEBUG
    Salamander::TraceRecyclePanel("directory-end-stop-refresh", HWindow, strlen(GetPath()), GetDiskPathW().size(),
                                 static_cast<DWORD>(panelPath == GetPath()), static_cast<DWORD>(wideDirectory == GetDiskPathW()));
#endif
    EndSuspendMode();
#ifdef _DEBUG
    Salamander::TraceRecyclePanel("directory-end-suspend", HWindow, strlen(GetPath()), GetDiskPathW().size(),
                                 static_cast<DWORD>(panelPath == GetPath()), static_cast<DWORD>(wideDirectory == GetDiskPathW()));
#endif

    if (!succeeded)
    {
        wchar_t message[280];
        swprintf_s(message, _countof(message),
                   L"Directory recycling failed (HRESULT 0x%08lX). "
                   L"No permanent-delete fallback was attempted.",
                   static_cast<unsigned long>(shellError));
        MessageBoxW(HWindow, message, L"Unicode directory deletion",
                    MB_OK | MB_ICONWARNING);
        return TRUE;
    }

#ifdef _DEBUG
    Salamander::TraceRecyclePanel("directory-post-notification", HWindow, strlen(GetPath()), GetDiskPathW().size(),
                                 static_cast<DWORD>(panelPath == GetPath()), 0);
#endif
    MainWindow->PostChangeOnPathNotification(panelPath.c_str(), FALSE);
    return TRUE;
}

// F5 of a uniquely identified Unicode or long-path directory. Keep the
// original ANSI operation/dialog for normal short ASCII directory copies.
// The existing clipboard copy engine stages one complete, bounded subtree
// before publishing its final name without replacing any existing entry.
BOOL CFilesWindow::TryUnicodeSingleDirectoryCopy(CActionType type, CFilesWindow* target)
{
    if (type != atCopy || !Is(ptDisk) || target == NULL || !target->Is(ptDisk))
        return FALSE;

    const int selectedCount = GetSelCount();
    if (selectedCount > 1)
        return FALSE;
    int index = GetCaretIndex();
    if (selectedCount == 1 && GetSelItems(1, &index) != 1)
        return FALSE;
    if (index < 0 || index >= Dirs->Count)
        return FALSE;

    const CFileData& entry = Dirs->At(index);
    if (strcmp(entry.Name, "..") == 0 ||
        (entry.Attr & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
        (entry.Attr & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
        return FALSE;

    const bool needsUnicodeCopy =
        HasLongDiskPath() || target->HasLongDiskPath() ||
        !Salamander::IsExactAnsiName(GetPath(), GetDiskPathW().c_str()) ||
        !Salamander::IsExactAnsiName(target->GetPath(), target->GetDiskPathW().c_str()) ||
        UnicodeDiskNames.IsUnsafeAnsiName(entry.Name) ||
        Salamander::ExceedsLegacyTransferPathLimit(
            strlen(GetPath()), strlen(target->GetPath()), entry.NameLen, MAX_PATH);
    if (!needsUnicodeCopy)
        return FALSE; // Preserve the original short-path UI and copy semantics.

    const std::string alias(entry.Name);
    std::wstring originalName;
    if (!UnicodeDiskNames.TryGetRow(entry.Name, originalName))
        return FALSE; // Do not infer a Unicode directory from an ACP alias.

    const std::string sourcePanelPath(GetPath());
    const std::string targetPanelPath(target->GetPath());
    const std::wstring sourceDirectory = GetDiskPathW();
    const std::wstring targetDirectory = target->GetDiskPathW();
    if (sourceDirectory.empty() || targetDirectory.empty())
        return FALSE;

    Salamander::Utf16PathError validationError;
    Salamander::Utf16DiskPath sourceDir, targetDir, source, destination;
    Salamander::Utf16FileName component;
    if (!Salamander::Utf16DiskPath::TryCreateAbsolute(
            std::u16string(sourceDirectory.begin(), sourceDirectory.end()),
            sourceDir, validationError) ||
        !Salamander::Utf16DiskPath::TryCreateAbsolute(
            std::u16string(targetDirectory.begin(), targetDirectory.end()),
            targetDir, validationError) ||
        !Salamander::Utf16FileName::TryCreate(
            std::u16string(originalName.begin(), originalName.end()),
            component, validationError) ||
        !sourceDir.TryAppend(component, source, validationError) ||
        !targetDir.TryAppend(component, destination, validationError))
        return FALSE;

    DWORD error = ERROR_SUCCESS;
    std::wstring sourceExtended, targetDirectoryExtended, destinationExtended;
    if (!Salamander::UnicodeFileOperationsDetail::TryGetExtendedPath(
            source, sourceExtended, error) ||
        !Salamander::UnicodeFileOperationsDetail::TryGetExtendedPath(
            targetDir, targetDirectoryExtended, error) ||
        !Salamander::UnicodeFileOperationsDetail::TryGetExtendedPath(
            destination, destinationExtended, error))
        return FALSE;

    const DWORD sourceAttributes = GetFileAttributesW(sourceExtended.c_str());
    const DWORD targetAttributes = GetFileAttributesW(targetDirectoryExtended.c_str());
    if (sourceAttributes == INVALID_FILE_ATTRIBUTES ||
        (sourceAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) !=
            FILE_ATTRIBUTE_DIRECTORY ||
        targetAttributes == INVALID_FILE_ATTRIBUTES ||
        (targetAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) !=
            FILE_ATTRIBUTE_DIRECTORY ||
        GetFileAttributesW(destinationExtended.c_str()) != INVALID_FILE_ATTRIBUTES ||
        GetLastError() != ERROR_FILE_NOT_FOUND)
        return FALSE;

    std::wstring resolvedName;
    if (Salamander::ResolveUnicodePanelFileName(
            sourceDirectory.c_str(), alias.c_str(), resolvedName, error) !=
            Salamander::UnicodePanelNameResult::Unique ||
        resolvedName != originalName)
        return FALSE;

    UnicodeTransferCriteria filters;
    if (!filters.Prepare(HWindow, L"Unicode directory copy"))
        return TRUE;

    // Snapshot the selected directory's actual identity before confirmation.
    BY_HANDLE_FILE_INFORMATION expectedRoot{};
    const HANDLE root = Salamander::OpenUnicodeClipboardSource(
        sourceExtended, DROPEFFECT_COPY, expectedRoot, error, false, true);
    if (root == INVALID_HANDLE_VALUE)
    {
        MessageBoxW(HWindow, GetErrorTextW(error), L"Unicode directory copy",
                    MB_OK | MB_ICONWARNING);
        return TRUE;
    }
    const bool clearReadOnly = Salamander::ResolveUnicodeCopyReadOnly(
        Configuration.ClearReadOnly != FALSE, source, root);
    CloseHandle(root);
    if (!(expectedRoot.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        return TRUE;

    BY_HANDLE_FILE_INFORMATION expectedTargetParent{};
    const HANDLE targetParent = Salamander::OpenUnicodeTreeTargetParent(targetDir, expectedTargetParent, error);
    if (targetParent == INVALID_HANDLE_VALUE)
    {
        MessageBoxW(HWindow, GetErrorTextW(error), L"Unicode directory copy",
                    MB_OK | MB_ICONWARNING);
        return TRUE;
    }
    CloseHandle(targetParent);

    bool copySecurity = filters.Options.CopySecurity != FALSE;
    if (!ConfirmUnicodeCopySecurity(HWindow, targetDirectoryExtended, copySecurity))
        return TRUE;

    const std::wstring prompt =
        L"Copy this Unicode directory and its contents to the other panel?\n\n" +
        originalName + L"\n\nDestination: " + targetDirectory +
        L"\n\nExisting directories will not be overwritten. "
        L"Large or complex subtrees require the background copy engine.";
    if (MessageBoxW(HWindow, prompt.c_str(), L"Unicode directory copy",
                    MB_OKCANCEL | MB_ICONQUESTION) != IDOK)
        return TRUE;

    // Modal dialogs allow the source and target to change. Refuse the
    // operation if the exact selected name, directories or collision
    // preconditions are no longer valid.
    if (sourcePanelPath != GetPath() || targetPanelPath != target->GetPath() ||
        sourceDirectory != GetDiskPathW() || targetDirectory != target->GetDiskPathW())
    {
        MessageBoxW(HWindow, L"The directory identity or destination changed. "
                    L"No copy was started.", L"Unicode directory copy",
                    MB_OK | MB_ICONWARNING);
        return TRUE;
    }
    resolvedName.clear();
    const DWORD currentSourceAttributes = GetFileAttributesW(sourceExtended.c_str());
    const DWORD currentTargetAttributes = GetFileAttributesW(targetDirectoryExtended.c_str());
    const DWORD currentDestinationAttributes = GetFileAttributesW(destinationExtended.c_str());
    const DWORD destinationLookupError = currentDestinationAttributes == INVALID_FILE_ATTRIBUTES
        ? GetLastError() : ERROR_ALREADY_EXISTS;
    if (Salamander::ResolveUnicodePanelFileName(
            sourceDirectory.c_str(), alias.c_str(), resolvedName, error) !=
            Salamander::UnicodePanelNameResult::Unique ||
        resolvedName != originalName ||
        currentSourceAttributes == INVALID_FILE_ATTRIBUTES ||
        (currentSourceAttributes &
         (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) !=
            FILE_ATTRIBUTE_DIRECTORY ||
        currentTargetAttributes == INVALID_FILE_ATTRIBUTES ||
        (currentTargetAttributes &
         (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) !=
            FILE_ATTRIBUTE_DIRECTORY ||
        destinationLookupError != ERROR_FILE_NOT_FOUND)
    {
        MessageBoxW(HWindow, L"The directory identity or destination changed. "
                    L"No copy was started.", L"Unicode directory copy",
                    MB_OK | MB_ICONWARNING);
        return TRUE;
    }

    // Apply the original file predicates recursively, and prune directory
    // nodes with no surviving descendants only if SkipEmptyDirs is set.
    Salamander::UnicodeTreeCopyPolicy policy;
    policy.context = &filters;
    policy.matchesFile = [](void* context, std::wstring_view name,
                            const WIN32_FILE_ATTRIBUTE_DATA& attributes)
    {
        return static_cast<UnicodeTransferCriteria*>(context)->Matches(name, attributes);
    };
    policy.skipEmptyDirectories = filters.Options.SkipEmptyDirs != FALSE;
    policy.preserveDirectoryTime = filters.Options.PreserveDirTime != FALSE;
    policy.copyBasicDirectoryAttributes = true;
    policy.copyBasicFileAttributes = true;
    policy.preserveFileArchive = filters.Options.CopyAttrs != FALSE;
    policy.preserveDirectoryCompression = filters.Options.CopyAttrs != FALSE;
    policy.copyFileCompression = true;
    policy.preserveFileCompression = filters.Options.CopyAttrs != FALSE;
    policy.copySecurity = copySecurity;
    policy.ignoreAlternateStreams = filters.Options.IgnoreADS != FALSE;
    policy.preserveNamedStreams = true;
    policy.clearReadOnly = clearReadOnly;
    ULONGLONG remainingBytes = 16ULL * 1024 * 1024;
    bool published = false;
    bool succeeded = false;
    BeginSuspendMode();
    BeginStopRefresh();
    try
    {
        succeeded = Salamander::CopyUnicodeClipboardTree(
            source, targetDir, destination, remainingBytes, error,
            &policy, &expectedRoot, &published, &expectedTargetParent);
    }
    catch (const std::bad_alloc&)
    {
        error = ERROR_NOT_ENOUGH_MEMORY;
    }
    catch (...)
    {
        error = ERROR_GEN_FAILURE;
    }
    EndStopRefresh();
    EndSuspendMode();

    if (!succeeded)
    {
        wchar_t message[280];
        swprintf_s(message, _countof(message),
                   L"Unicode directory copy failed (Win32 %lu). "
                   L"An unpublished temporary subtree may remain in the "
                   L"destination folder; verify it before removing anything. "
                   L"No existing target was intentionally overwritten.", error);
        MessageBoxW(HWindow, message, L"Unicode directory copy",
                    MB_OK | MB_ICONWARNING);
        return TRUE;
    }

    if (published)
        MainWindow->PostChangeOnPathNotification(targetPanelPath.c_str(), FALSE);
    else
        MessageBoxW(HWindow, L"No files or nonempty directories match the saved transfer filters.",
                    L"Unicode directory copy", MB_OK | MB_ICONINFORMATION);
    return TRUE;
}

// Move an entire ordinary directory subtree using a same-volume Win32 W
// rename. No recursive ANSI file operations, reparse-point traversal or
// cross-volume copy/delete is attempted. This deliberately handles only one
// explicitly focused/selected directory.
BOOL CFilesWindow::TryUnicodeSingleDirectoryMove(CActionType type, CFilesWindow* target)
{
    if (type != atMove || !Is(ptDisk) || target == NULL || !target->Is(ptDisk))
        return FALSE;

    const int selectionCount = GetSelCount();
    if (selectionCount > 1)
        return FALSE;
    int index = GetCaretIndex();
    if (selectionCount == 1 && GetSelItems(1, &index) != 1)
        return FALSE;
    if (index < 0 || index >= Dirs->Count)
        return FALSE;

    const CFileData& entry = Dirs->At(index);
    if (strcmp(entry.Name, "..") == 0 ||
        (entry.Attr & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
        (entry.Attr & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
        return FALSE;

    const std::string alias(entry.Name);
    std::wstring originalName;
    // Row identities are keyed by the allocation of CFileData::Name.
    // A copied std::string alias has different storage and cannot resolve.
    // The original UTF-16 row is the only identity used for the move.
    // Even a best-fit ACP alias is safe when an independent W enumeration
    // below confirms there is exactly one corresponding disk entry.
    if (!UnicodeDiskNames.TryGetRow(entry.Name, originalName))
        return FALSE;

    const std::string sourcePanelPath(GetPath());
    const std::string targetPanelPath(target->GetPath());
    const std::wstring sourceDirectory = GetDiskPathW();
    const std::wstring targetDirectory = target->GetDiskPathW();
    if (sourceDirectory.empty() || targetDirectory.empty())
        return FALSE;

    Salamander::Utf16PathError validationError;
    Salamander::Utf16DiskPath sourceDir, targetDir, source, destination;
    Salamander::Utf16FileName component;
    if (!Salamander::Utf16DiskPath::TryCreateAbsolute(
            std::u16string(sourceDirectory.begin(), sourceDirectory.end()),
            sourceDir, validationError) ||
        !Salamander::Utf16DiskPath::TryCreateAbsolute(
            std::u16string(targetDirectory.begin(), targetDirectory.end()),
            targetDir, validationError) ||
        !Salamander::Utf16FileName::TryCreate(
            std::u16string(originalName.begin(), originalName.end()),
            component, validationError) ||
        !sourceDir.TryAppend(component, source, validationError) ||
        !targetDir.TryAppend(component, destination, validationError))
        return FALSE;

    const std::wstring originalSource(source.Value().begin(), source.Value().end());
    const std::wstring originalTarget(destination.Value().begin(), destination.Value().end());
    if (CompareStringOrdinal(originalSource.c_str(), -1,
                             originalTarget.c_str(), -1, TRUE) == CSTR_EQUAL)
        return FALSE;

    DWORD error = ERROR_SUCCESS;
    std::wstring sourceExtended, targetDirectoryExtended, destinationExtended;
    if (!Salamander::UnicodeFileOperationsDetail::TryGetExtendedPath(
            source, sourceExtended, error) ||
        !Salamander::UnicodeFileOperationsDetail::TryGetExtendedPath(
            targetDir, targetDirectoryExtended, error) ||
        !Salamander::UnicodeFileOperationsDetail::TryGetExtendedPath(
            destination, destinationExtended, error))
        return FALSE;

    const DWORD targetAttributes = GetFileAttributesW(targetDirectoryExtended.c_str());
    const DWORD sourceAttributes = GetFileAttributesW(sourceExtended.c_str());
    if (targetAttributes == INVALID_FILE_ATTRIBUTES ||
        (targetAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
        (targetAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0 ||
        sourceAttributes == INVALID_FILE_ATTRIBUTES ||
        (sourceAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
        (sourceAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
        return FALSE;
    if (GetFileAttributesW(destinationExtended.c_str()) != INVALID_FILE_ATTRIBUTES ||
        GetLastError() != ERROR_FILE_NOT_FOUND)
        return FALSE;

    std::wstring resolvedName;
    if (Salamander::ResolveUnicodePanelFileName(
            sourceDirectory.c_str(), alias.c_str(), resolvedName, error) !=
            Salamander::UnicodePanelNameResult::Unique ||
        resolvedName != originalName)
        return FALSE;

    const std::wstring prompt =
        L"Move this directory and its entire contents within the same volume?\n\n" +
        originalName + L"\n\nDestination: " + targetDirectory +
        L"\n\nExisting destinations will not be overwritten. "
        L"Cross-volume moves are not supported.";
    if (MessageBoxW(HWindow, prompt.c_str(), L"Unicode directory move",
                    MB_OKCANCEL | MB_ICONQUESTION) != IDOK)
        return TRUE;

    // The confirmation dialog can allow background filesystem changes.
    // Revalidate identities and paths before the atomic move.
    if (sourcePanelPath != GetPath() || targetPanelPath != target->GetPath())
        return TRUE;
    resolvedName.clear();
    const bool identitiesStable =
        Salamander::ResolveUnicodePanelFileName(
            sourceDirectory.c_str(), alias.c_str(), resolvedName, error) ==
            Salamander::UnicodePanelNameResult::Unique &&
        resolvedName == originalName;
    const DWORD currentTargetAttributes =
        GetFileAttributesW(targetDirectoryExtended.c_str());
    if (!identitiesStable ||
        currentTargetAttributes == INVALID_FILE_ATTRIBUTES ||
        (currentTargetAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 ||
        (currentTargetAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
    {
        MessageBoxW(HWindow, L"The directory identity or destination changed. "
                    L"No files were moved.", L"Unicode directory move",
                    MB_OK | MB_ICONWARNING);
        return TRUE;
    }

    BeginSuspendMode();
    BeginStopRefresh();
    const bool succeeded = Salamander::TryMoveUnicodeDirectoryNoOverwrite(
        source, destination, error);
    EndStopRefresh();
    EndSuspendMode();

    if (!succeeded)
    {
        wchar_t message[230];
        swprintf_s(message, _countof(message),
                   L"The directory move failed (Win32 error %lu). "
                   L"No recursive copy/delete fallback was attempted.", error);
        MessageBoxW(HWindow, message, L"Unicode directory move",
                    MB_OK | MB_ICONWARNING);
        return TRUE;
    }

    MainWindow->PostChangeOnPathNotification(sourcePanelPath.c_str(), FALSE);
    MainWindow->PostChangeOnPathNotification(targetPanelPath.c_str(), FALSE);
    return TRUE;
}

// A plug-in invoked through the unchanged ANSI ABI must not receive a
// lossy panel filename or a path beyond MAX_PATH. This includes arbitrary
// menu plug-ins that do not use the standard FilesAction dispatch.
BOOL CFilesWindow::HasUnsupportedLegacyPluginSelection()
{
    if (!Is(ptDisk))
        return FALSE;
    if (HasLongDiskPath() ||
        !Salamander::IsExactAnsiName(GetPath(), GetDiskPathW().c_str()))
        return TRUE;
    const auto unsafe = [this, pathLength = strlen(GetPath())](const CFileData& entry) {
        return pathLength + entry.NameLen + 1 >= MAX_PATH ||
            UnicodeDiskNames.IsUnsafeAnsiName(entry.Name);
    };

    const int directoryCount = Dirs->Count;
    const int count = directoryCount + Files->Count;
    const int selectedCount = GetSelCount();
    if (selectedCount == 0)
    {
        const int index = GetCaretIndex();
        if (index < 0 || index >= count)
            return FALSE;
        const CFileData& item = index < directoryCount
            ? Dirs->At(index) : Files->At(index - directoryCount);
        if (index < directoryCount && strcmp(item.Name, "..") == 0)
            return FALSE; // synthetic navigation row, not a disk identity
        return unsafe(item);
    }
    for (int index = 0; index < count; ++index)
    {
        const CFileData& item = index < directoryCount
            ? Dirs->At(index) : Files->At(index - directoryCount);
        if (item.Selected && unsafe(item))
            return TRUE;
    }
    return FALSE;
}

// countSizeMode - 0 normal calculation, 1 calculation for the selected item,
// 2 calculation for all subdirectories
void CFilesWindow::FilesAction(CActionType type, CFilesWindow* target, int countSizeMode)
{
    CALL_STACK_MESSAGE3("CFilesWindow::FilesAction(%d, , %d)", type, countSizeMode);
    if (Dirs->Count + Files->Count == 0)
        return;

    // A short panel path can still be a lossy ACP projection of a UTF-16
    // directory. The legacy engine cannot safely address an ASCII leaf
    // below such a parent, even though neither path exceeds MAX_PATH.
    const bool sourceDirectoryNeedsWide =
        Is(ptDisk) &&
        !Salamander::IsExactAnsiName(GetPath(), GetDiskPathW().c_str());
    const bool targetDirectoryNeedsWide =
        (type == atCopy || type == atMove) && target != NULL &&
        target->Is(ptDisk) &&
        !Salamander::IsExactAnsiName(
            target->GetPath(), target->GetDiskPathW().c_str());

    // A selected Unicode directory must never enter the fixed-buffer ANSI
    // recursive deletion engine. This handler preserves the user's delete
    // versus Recycle Bin policy and rejects ambiguous wide identities.
    if (type == atDelete && countSizeMode == 0 &&
        TryUnicodeSingleDirectoryDelete())
        return;

    // Long folders must never enter the fixed-buffer ANSI operation engine.
    // Use the existing W-only transfer path for ordinary selected files.
    if (HasLongDiskPath() || sourceDirectoryNeedsWide ||
        targetDirectoryNeedsWide ||
        ((type == atCopy || type == atMove) &&
         target != NULL && target->HasLongDiskPath()))
    {
        if (countSizeMode == 0 &&
            (TryUnicodeMultiFileTransfer(type, target) ||
             TryUnicodeSingleFileTransfer(type, target) ||
             TryUnicodeSingleDirectoryCopy(type, target) ||
             TryUnicodeSingleDirectoryMove(type, target) ||
             (type == atDelete && TryUnicodeSingleFileDelete())))
            return;
        SalMessageBox(HWindow,
                      "This long directory requires a native Unicode file operation. "
                      "The requested operation is unavailable; no files were changed.",
                      LoadStr(IDS_ERRORTITLE), MB_OK | MB_ICONEXCLAMATION);
        return;
    }

    // The legacy disk operation engine addresses files through ANSI names.
    // Such a name cannot safely identify a Unicode file after substitution
    // with '?'. Reject the entire operation before selection changes, path
    // updates, dialogs, refresh suspension or filesystem side effects.
    if (Is(ptDisk) &&
        (type == atCopy || type == atMove || type == atDelete ||
         type == atChangeCase))
    {
        const int dirCount = Dirs->Count;
        const int itemCount = dirCount + Files->Count;
        const bool hasDiskTarget =
            (type == atCopy || type == atMove) &&
            target != NULL && target->Is(ptDisk);
        const std::size_t targetPathLength =
            hasDiskTarget ? strlen(target->GetPath()) : 0;
        const bool unsafe = Salamander::SelectionContainsLossyDiskName(
            static_cast<std::size_t>(itemCount),
            static_cast<std::size_t>(GetSelCount()),
            static_cast<std::size_t>(GetCaretIndex()),
            [this, dirCount, sourceLength = strlen(GetPath()),
             targetPathLength, hasDiskTarget](std::size_t index) -> Salamander::LegacyDiskEntryView {
                const CFileData& entry =
                    index < static_cast<std::size_t>(dirCount)
                        ? Dirs->At(static_cast<int>(index))
                        : Files->At(static_cast<int>(index) - dirCount);
                const bool overlong = hasDiskTarget
                    ? Salamander::ExceedsLegacyTransferPathLimit(
                          sourceLength, targetPathLength, entry.NameLen, MAX_PATH)
                    : Salamander::ExceedsLegacyDiskPathLimit(
                          sourceLength, entry.NameLen, MAX_PATH);
                return {entry.Name, entry.Selected != 0,
                        overlong || UnicodeDiskNames.IsUnsafeAnsiName(entry.Name)};
            });
        if (unsafe)
        {
            // Handle exactly one uniquely identified, ordinary file by W APIs.
            // Every other unsafe selection keeps the original no-write guard.
            if (countSizeMode == 0 &&
                (TryUnicodeMultiFileTransfer(type, target) ||
                 TryUnicodeSingleFileTransfer(type, target) ||
                 TryUnicodeSingleDirectoryCopy(type, target) ||
                 TryUnicodeSingleDirectoryMove(type, target) ||
                 (type == atDelete && TryUnicodeSingleFileDelete())))
                return;
            SalMessageBox(HWindow,
                          "This disk filename cannot be represented safely by the "
                          "legacy ANSI file-operation engine. No files were changed.",
                          LoadStr(IDS_ERRORTITLE), MB_OK | MB_ICONEXCLAMATION);
            return;
        }
    }

    // restore DefaultDir
    MainWindow->UpdateDefaultDir(MainWindow->GetActivePanel() == this);

    BOOL invertRecycleBin = (GetKeyState(VK_SHIFT) & 0x8000) != 0;

    if (!FilesActionInProgress)
    {
        if (CheckPath(TRUE) != ERROR_SUCCESS)
            return; // the source is always the current directory

        if (type != atCountSize && countSizeMode != 0)
            countSizeMode = 0; // just to be sure (only countSizeMode is checked later)

        FilesActionInProgress = TRUE;

        BeginSuspendMode(); // the snooper takes a break
        BeginStopRefresh(); // just to prevent path change notifications from being distributed

        //---  find out how many directories and files are selected
        BOOL subDir;
        if (Dirs->Count > 0)
            subDir = (strcmp(Dirs->At(0).Name, "..") == 0);
        else
            subDir = FALSE;

        int* indexes = NULL;
        int files = 0;
        int dirs = 0;
        int count = GetSelCount();
        if (countSizeMode == 0 && count > 0)
        {
            indexes = new int[count];
            if (indexes == NULL)
            {
                TRACE_E(LOW_MEMORY);
                FilesActionInProgress = FALSE;
                EndStopRefresh();
                EndSuspendMode(); // the snooper starts again now
                return;
            }
            else
            {
                GetSelItems(count, indexes);
                int i = count;
                while (i--)
                {
                    if (indexes[i] < Dirs->Count)
                        dirs++;
                    else
                        files++;
                }
            }
        }
        else
        {
            if (countSizeMode == 2) // calculate size of all subdirectories
            {
                count = Dirs->Count;
                if (subDir)
                    count--;
                if (count > 0)
                {
                    indexes = new int[count];
                    if (indexes == NULL)
                    {
                        TRACE_E(LOW_MEMORY);
                        FilesActionInProgress = FALSE;
                        EndStopRefresh();
                        EndSuspendMode(); // the snooper starts again now
                        return;
                    }
                    else
                    {
                        int i = (subDir ? 1 : 0);
                        int j;
                        for (j = 0; j < count; j++)
                            indexes[j] = i++;
                    }
                }
            }
            else
                count = 0;
        }

#ifndef _WIN64
        if (Windows64Bit && (type == atMove || type == atDelete))
        {
            int oneIndex;
            if (count == 0)
            {
                oneIndex = GetCaretIndex();
                if (oneIndex == 0 && subDir)
                    oneIndex = -1;
            }
            char redirectedDir[MAX_PATH];
            if ((count > 0 || oneIndex != -1) &&
                ContainsWin64RedirectedDir(this, count > 0 ? indexes : &oneIndex,
                                           count > 0 ? count : 1, redirectedDir, FALSE))
            {
                char msg[300 + MAX_PATH];
                _snprintf_s(msg, _TRUNCATE,
                            LoadStr(type == atMove ? IDS_ERRMOVESELCONTW64ALIAS : IDS_ERRDELETESELCONTW64ALIAS),
                            redirectedDir);
                SalMessageBox(HWindow, msg, LoadStr(IDS_ERRORTITLE), MB_OK | MB_ICONEXCLAMATION);

                if (indexes != NULL)
                    delete[] (indexes);
                FilesActionInProgress = FALSE;
                EndStopRefresh();
                EndSuspendMode(); // the snooper starts again now
                return;
            }
        }
#endif // _WIN64

        //---  build the target path for copy/move
        char path[2 * MAX_PATH + 200]; // +200 is a reserve (Windows can create paths longer than MAX_PATH)
        target->GetGeneralPath(path, 2 * MAX_PATH + 200);
        if (target->Is(ptDisk))
        {
            SalPathAppend(path, "*.*", 2 * MAX_PATH + 200);
        }
        else
        {
            if (target->Is(ptZIPArchive))
            {
                SalPathAddBackslash(path, 2 * MAX_PATH + 200);

                // if packing to the archive in the other panel is not possible, leave the path empty
                int format = PackerFormatConfig.PackIsArchive(target->GetZIPArchive());
                if (format != 0) // supported archive found
                {
                    if (!PackerFormatConfig.GetUsePacker(format - 1)) // no edit -> empty operation target
                    {
                        path[0] = 0;
                    }
                }
            }
            else
            {
                if (target->Is(ptPluginFS) && (type == atCopy || type == atMove))
                {
                    if (target->GetPluginFS()->NotEmpty() &&
                        (type == atCopy && target->GetPluginFS()->IsServiceSupported(FS_SERVICE_COPYFROMDISKTOFS) ||
                         type == atMove && target->GetPluginFS()->IsServiceSupported(FS_SERVICE_MOVEFROMDISKTOFS)))
                    {
                        // // this is just a modification of the target path text in the plugin -> no point in lowering the thread's priority
                        int selFiles = 0;
                        int selDirs = 0;
                        if (count > 0) // some files are selected
                        {
                            selFiles = files;
                            selDirs = count - files;
                        }
                        else // use the focused item
                        {
                            int index = GetCaretIndex();
                            if (index >= Dirs->Count)
                                selFiles = 1;
                            else
                                selDirs = 1;
                        }
                        if (!target->GetPluginFS()->CopyOrMoveFromDiskToFS(type == atCopy, 1,
                                                                           target->GetPluginFS()->GetPluginFSName(),
                                                                           HWindow, NULL, NULL, NULL,
                                                                           selFiles, selDirs, path, NULL))
                        {
                            path[0] = 0; // error while retrieving the target path
                        }
                        else
                        {
                            // convert the path to external format (before showing it in the dialog)
                            PluginFSConvertPathToExternal(path);
                        }
                    }
                    else
                    {
                        path[0] = 0; // no copy/move from disk to FS
                    }
                }
            }
        }
        if (path[0] != 0)
        {
            target->UserWorkedOnThisPath = TRUE; // default action = working with the path in the target panel
        }
        //---
        int recycle = 0;
        BOOL canUseRecycleBin = TRUE;
        if (type == atDelete)
        {
            if (MyGetDriveType(GetPath()) != DRIVE_FIXED)
            {
                recycle = 0;              // none
                canUseRecycleBin = FALSE; // it will not work because Windows does not support it
            }
            else
            {
                if (invertRecycleBin)
                {
                    if (Configuration.UseRecycleBin == 0)
                        recycle = 1; // for all
                    else
                        recycle = 0; // none
                }
                else
                    recycle = Configuration.UseRecycleBin;
            }
        }

        CFileData* f = NULL;
        char formatedFileName[MAX_PATH + 200]; // +200 is a reserve (Windows can create paths longer than MAX_PATH)
        char expanded[200];
        BOOL deleteLink = FALSE;
        if (count <= 1) // one selected item or none
        {
            if (countSizeMode != 2) // not calculating all subdirectory sizes (count is the number of selected items)
            {
                int i;
                if (count == 0)
                    i = GetCaretIndex();
                else
                    GetSelItems(1, &i);

                if (i < 0 || i >= Dirs->Count + Files->Count || // invalid index (no files)
                    i == 0 && subDir)                           // we do not work with ".."
                {
                    if (indexes != NULL)
                        delete[] (indexes);
                    FilesActionInProgress = FALSE;
                    EndStopRefresh();
                    EndSuspendMode(); // thesnooper starts again now
                    return;
                }
                BOOL isDir = i < Dirs->Count;
                f = isDir ? &Dirs->At(i) : &Files->At(i - Dirs->Count);
                expanded[0] = 0;
                if (type == atDelete && recycle != 1 && (f->Attr & FILE_ATTRIBUTE_REPARSE_POINT))
                { // it's a link (junction, symlink or volume mount point)
                    lstrcpyn(formatedFileName, GetPath(), MAX_PATH + 200);
                    ResolveSubsts(formatedFileName);
                    int repPointType;
                    if (SalPathAppend(formatedFileName, f->Name, MAX_PATH + 200) &&
                        GetReparsePointDestination(formatedFileName, NULL, 0, &repPointType, TRUE))
                    {
                        lstrcpy(expanded, LoadStr(repPointType == 1 /* MOUNT POINT */ ? IDS_QUESTION_VOLMOUNTPOINT : repPointType == 2 /* JUNCTION POINT */ ? IDS_QUESTION_JUNCTION
                                                                                                                                                            : IDS_QUESTION_SYMLINK));
                        deleteLink = TRUE;
                    }
                }
                AlterFileName(formatedFileName, f->Name, -1, Configuration.FileNameFormat, 0, isDir);
                if (expanded[0] == 0)
                    lstrcpy(expanded, LoadStr(isDir ? IDS_QUESTION_DIRECTORY : IDS_QUESTION_FILE));
            }
            else
                expanded[0] = 0; // not used
        }
        else // `count - files` directories and `files` files
        {
            ExpandPluralFilesDirs(expanded, 200, files, count - files, epfdmNormal, FALSE);
        }

        int resID = 0;
        switch (type)
        {
        case atCopy:
            resID = IDS_COPYTO;
            break;
        case atMove:
            resID = IDS_MOVETO;
            break;
        case atDelete:
        {
            switch (recycle)
            {
            case 0:
                resID = IDS_CONFIRM_DELETE;
                break;
            case 1:
                break; // this message will not be shown because DeleteThroughRecycleBin performs the confirmation
            case 2:
                resID = deleteLink ? IDS_CONFIRM_DELETE : IDS_CONFIRM_DELETE2;
                break;
            }
            break;
        }
        }
        CTruncatedString str;
        char subject[MAX_PATH + 100 + 200]; // + 200 is a reserve (Windows can create paths longer than MAX_PATH)
        if (resID != 0)
        {
            sprintf(subject, LoadStr(resID), expanded);
            str.Set(subject, count > 1 ? NULL : formatedFileName);
        }

        //---
        int res;
        DWORD clusterSize = 0;
        CChangeCaseData changeCaseData;
        CCriteriaData criteria;
        if (CopyMoveOptions.Get() != NULL) // if they exist, load the defaults
            criteria = *CopyMoveOptions.Get();
        CCriteriaData* criteriaPtr = NULL; // pointer to 'criteria'; if NULL, they are ignored
        BOOL copyToExistingDir = FALSE;
        char nextFocus[MAX_PATH + 200]; // + 200 is a reserve (Windows can create paths longer than MAX_PATH)
        nextFocus[0] = 0;
        char* mask = NULL;
        std::wstring moveRoot;
        BY_HANDLE_FILE_INFORMATION moveRootIdentity{};
        if (type == atMove && count <= 1 && f != NULL && Is(ptDisk) &&
            (f->Attr & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) == FILE_ATTRIBUTE_DIRECTORY)
        {
            std::wstring name;
            DWORD error;
            if (UnicodeDiskNames.TryGetRow(f->Name, name) &&
                Salamander::IsExactAnsiName(f->Name, name.c_str()))
            {
                std::wstring absolute = GetDiskPathW();
                if (!absolute.empty() && absolute.back() != L'\\')
                    absolute += L'\\';
                absolute += name;
                if (!Salamander::TryMakeExtendedLengthPath(absolute.c_str(), moveRoot, error) ||
                    !Salamander::ReadDirectoryDeleteIdentity(moveRoot, moveRootIdentity, error))
                    moveRoot.clear();
            }
        }
        switch (type)
        {
        case atCopy:
        case atMove:
        {
            BOOL havePermissions = FALSE;
            BOOL supportsADS = IsPathOnVolumeSupADS(GetPath(), NULL);
            DWORD dummy1, flags;
            char dummy2[MAX_PATH];
            if (MyGetVolumeInformation(GetPath(), NULL, NULL, NULL, NULL, 0, NULL, &dummy1, &flags, dummy2, MAX_PATH))
                havePermissions = (flags & FS_PERSISTENT_ACLS) != 0;
            while (1)
            {
                if (strlen(path) >= 2 * MAX_PATH)
                    path[0] = 0; // the path is too long; this is not an ideal solution
                res = (int)CCopyMoveMoreDialog(HWindow, path, 2 * MAX_PATH,
                                               (type == atCopy) ? LoadStr(IDS_COPY) : LoadStr(IDS_MOVE), &str,
                                               (type == atCopy) ? IDD_COPYDIALOG : IDD_MOVEDIALOG,
                                               Configuration.CopyHistory, COPY_HISTORY_SIZE,
                                               &criteria, havePermissions, supportsADS)
                          .Execute();
                if (!havePermissions)
                    criteria.CopySecurity = FALSE;
                if (res != IDOK)
                    break;
                criteriaPtr = criteria.IsDirty() ? &criteria : NULL;
                UpdateWindow(MainWindow->HWindow);

                if (!IsPluginFSPath(path) &&
                    (path[0] != 0 && path[1] == ':' ||                                             // paths like X:...
                     (path[0] == '/' || path[0] == '\\') && (path[1] == '/' || path[1] == '\\') || // UNC paths
                     Is(ptDisk) || Is(ptZIPArchive)))                                              // disk/archive relative paths
                {                                                                                  // it's a disk path (absolute or relative) - convert all '/' to '\' and remove duplicate '\'
                    SlashesToBackslashesAndRemoveDups(path);
                }

                int len = (int)strlen(path);
                BOOL backslashAtEnd = (len > 0 && path[len - 1] == '\\'); // path ends with a backslash -> must be a directory
                BOOL mustBePath = (len == 2 && LowerCase[path[0]] >= 'a' && LowerCase[path[0]] <= 'z' &&
                                   path[1] == ':'); // a path like "c:" must remain a path (not a file) even after expansion

                int pathType;
                BOOL pathIsDir;
                char* secondPart;
                char textBuf[2 * MAX_PATH + 200];
                if (ParsePath(path, pathType, pathIsDir, secondPart,
                              type == atCopy ? LoadStr(IDS_ERRORCOPY) : LoadStr(IDS_ERRORMOVE),
                              count <= 1 ? nextFocus : NULL, NULL, 2 * MAX_PATH))
                {
                    // use 'if' instead of a 'switch' to ensure that 'break' and 'continue' work correctly
                    if (pathType == PATH_TYPE_WINDOWS) // Windows path (drive + UNC)
                    {
                        if (strlen(path) >= MAX_PATH)
                        {
                            SalMessageBox(HWindow, LoadStr(IDS_TOOLONGPATH),
                                          (type == atCopy) ? LoadStr(IDS_ERRORCOPY) : LoadStr(IDS_ERRORMOVE),
                                          MB_OK | MB_ICONEXCLAMATION);
                            continue;
                        }

                        CFileData* dir = (count == 0) ? f : ((indexes[0] < Dirs->Count) ? &Dirs->At(indexes[0]) : &Files->At(indexes[0] - Dirs->Count));

                        if (SalSplitWindowsPath(HWindow, LoadStr(type == atCopy ? IDS_COPY : IDS_MOVE),
                                                LoadStr(type == atCopy ? IDS_ERRORCOPY : IDS_ERRORMOVE),
                                                count, path, secondPart, pathIsDir, backslashAtEnd || mustBePath,
                                                dir->Name, GetPath(), mask))
                        {
                            if (nextFocus[0] != 0 && secondPart[0] == 0)
                                copyToExistingDir = TRUE;
                            break; // exit the Copy/Move loop and perform the operation
                        }
                        else
                        {
                            continue; // back to the Copy/Move dialog
                        }
                    }
                    else
                    {
                        if (pathType == PATH_TYPE_ARCHIVE) // path into an archive
                        {
                            if (strlen(secondPart) >= MAX_PATH) // is the path inside the archive too long?
                            {
                                SalMessageBox(HWindow, LoadStr(IDS_TOOLONGPATH),
                                              (type == atCopy) ? LoadStr(IDS_ERRORCOPY) : LoadStr(IDS_ERRORMOVE),
                                              MB_OK | MB_ICONEXCLAMATION);
                                continue;
                            }

                            if (criteriaPtr != NULL && Configuration.CnfrmCopyMoveOptionsNS) // archives do not support the options from the Copy/Move dialog
                            {
                                MSGBOXEX_PARAMS params;
                                memset(&params, 0, sizeof(params));
                                params.HParent = HWindow;
                                params.Flags = MB_OK | MB_ICONINFORMATION | MSGBOXEX_HINT;
                                params.Caption = LoadStr(IDS_INFOTITLE);
                                params.Text = LoadStr(IDS_MOVECOPY_OPTIONS_NOTSUPPORTED);
                                params.CheckBoxText = LoadStr(IDS_MOVECOPY_OPTIONS_NOTSUPPORTED_AGAIN);
                                int dontShow = !Configuration.CnfrmCopyMoveOptionsNS;
                                params.CheckBoxValue = &dontShow;
                                SalMessageBoxEx(&params);
                                Configuration.CnfrmCopyMoveOptionsNS = !dontShow;
                            }

                            CPanelTmpEnumData data;
                            int oneIndex = -1;
                            if (count > 0) // some files are selected
                            {
                                data.IndexesCount = count;
                                data.Indexes = indexes; // deallocated via 'indexes'
                            }
                            else // use the focused item
                            {
                                oneIndex = GetCaretIndex();
                                data.IndexesCount = 1;
                                data.Indexes = &oneIndex; // not deallocated
                            }
                            data.CurrentIndex = 0;
                            data.ZIPPath = GetZIPPath();
                            data.Dirs = Dirs;
                            data.Files = Files;
                            data.ArchiveDir = GetArchiveDir();
                            lstrcpyn(data.WorkPath, GetPath(), MAX_PATH);
                            data.EnumLastDir = NULL;
                            data.EnumLastIndex = -1;

                            //---  check if it's a zero-size file
                            BOOL nullFile;
                            BOOL hasPath = *secondPart != 0;
                            if (hasPath && !backslashAtEnd && !mustBePath) // check whether they used an operational mask -> we are not able to handle that
                            {
                                SalMessageBox(HWindow, LoadStr(IDS_MOVECOPY_OPMASKSNOTSUP),
                                              (type == atCopy) ? LoadStr(IDS_ERRORCOPY) : LoadStr(IDS_ERRORMOVE),
                                              MB_OK | MB_ICONEXCLAMATION);
                                continue; // back to the copy/move dialog
                            }

                            *secondPart = 0; // 'path' holds the archive file name
                            BOOL haveSize = FALSE;
                            CQuadWord size;
                            DWORD err;
                            HANDLE hFile = HANDLES_Q(CreateFile(path, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, NULL));
                            if (hFile != INVALID_HANDLE_VALUE)
                            {
                                haveSize = SalGetFileSize(hFile, size, err);
                                HANDLES(CloseHandle(hFile));
                            }
                            else
                                err = GetLastError();
                            if (haveSize)
                            {
                                nullFile = (size == CQuadWord(0, 0));

                                //---  if it is a zero-size file, we must delete it; archivers cannot handle such files
                                DWORD nullFileAttrs;
                                if (nullFile)
                                {
                                    nullFileAttrs = SalGetFileAttributes(path);
                                    ClearReadOnlyAttr(path, nullFileAttrs); // so it's possible to delete even read-only files
                                    DeleteFile(path);
                                }
                                //---  custom packing
                                SetCurrentDirectory(GetPath());
                                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
                                if (PackCompress(HWindow, this, path, hasPath ? secondPart + 1 : "",
                                                 type == atMove, GetPath(), PanelEnumDiskSelection, &data))
                                {                   // packing succeeded
                                    if (nullFile && // a zero-size file might have a different compressed attribute; set the archive to the same
                                        nullFileAttrs != INVALID_FILE_ATTRIBUTES)
                                    {
                                        HANDLE hFile2 = HANDLES_Q(CreateFile(path, GENERIC_READ | GENERIC_WRITE,
                                                                             0, NULL, OPEN_EXISTING,
                                                                             0, NULL));
                                        if (hFile2 != INVALID_HANDLE_VALUE)
                                        {
                                            // restore the 'compressed' flag; it simply doesn't work on FAT or FAT32
                                            USHORT state = (nullFileAttrs & FILE_ATTRIBUTE_COMPRESSED) ? COMPRESSION_FORMAT_DEFAULT : COMPRESSION_FORMAT_NONE;
                                            ULONG length;
                                            DeviceIoControl(hFile2, FSCTL_SET_COMPRESSION, &state,
                                                            sizeof(USHORT), NULL, 0, &length, FALSE);
                                            HANDLES(CloseHandle(hFile2));
                                            SetFileAttributes(path, nullFileAttrs);
                                        }
                                    }
                                    SetSel(FALSE, -1, TRUE);                        // explicit redraw
                                    PostMessage(HWindow, WM_USER_SELCHANGED, 0, 0); // sel-change notify
                                }
                                else
                                {
                                    if (nullFile) // The previous attempt failed, so we have to create it again
                                    {
                                        HANDLE hFile2 = HANDLES_Q(CreateFile(path, GENERIC_READ | GENERIC_WRITE,
                                                                             0, NULL, OPEN_ALWAYS,
                                                                             0, NULL));
                                        if (hFile2 != INVALID_HANDLE_VALUE)
                                        {
                                            if (nullFileAttrs != INVALID_FILE_ATTRIBUTES)
                                            {
                                                // restore the "compressed" flag; on FAT and FAT32 it simply doesn't work
                                                USHORT state = (nullFileAttrs & FILE_ATTRIBUTE_COMPRESSED) ? COMPRESSION_FORMAT_DEFAULT : COMPRESSION_FORMAT_NONE;
                                                ULONG length;
                                                DeviceIoControl(hFile2, FSCTL_SET_COMPRESSION, &state,
                                                                sizeof(USHORT), NULL, 0, &length, FALSE);
                                            }
                                            HANDLES(CloseHandle(hFile2));
                                            if (nullFileAttrs != INVALID_FILE_ATTRIBUTES)
                                                SetFileAttributes(path, nullFileAttrs);
                                        }
                                    }
                                }
                                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
                                SetCurrentDirectoryToSystem();

                                UpdateWindow(MainWindow->HWindow);

                                //---  refresh of non-auto-refreshed directories
                                // change in the directory with the target archive (the archive file changes)
                                CutDirectory(path); // 'path' is the archive name -> must always succeed
                                MainWindow->PostChangeOnPathNotification(path, FALSE);
                                if (type == atMove)
                                {
                                    // changes on the source path (file/directory deletion should take place when moving a file into the archive
                                    MainWindow->PostChangeOnPathNotification(GetPath(), TRUE);
                                }
                            }
                            else
                            {
                                sprintf(textBuf, LoadStr(IDS_FILEERRORFORMAT), path, GetErrorText(err));
                                SalMessageBox(HWindow, textBuf,
                                              (type == atCopy) ? LoadStr(IDS_ERRORCOPY) : LoadStr(IDS_ERRORMOVE),
                                              MB_OK | MB_ICONEXCLAMATION);
                                if (hasPath)
                                    *secondPart = '\\'; // restore the path - we will edit it in the Copy/Move dialog
                                if (backslashAtEnd || mustBePath)
                                    SalPathAddBackslash(path, 2 * MAX_PATH + 200);
                                continue; // back to the copy/move dialog
                            }

                            if (indexes != NULL)
                                delete[] (indexes);
                            //---  if a Salamander window is active, suspend mode ends
                            EndStopRefresh();
                            EndSuspendMode();
                            FilesActionInProgress = FALSE;
                            return;
                        }
                        else
                        {
                            if (pathType == PATH_TYPE_FS) // file system path
                            {
                                if (strlen(secondPart) >= MAX_PATH) // is the user-entered part of the FS path too long?
                                {
                                    SalMessageBox(HWindow, LoadStr(IDS_TOOLONGPATH),
                                                  (type == atCopy) ? LoadStr(IDS_ERRORCOPY) : LoadStr(IDS_ERRORMOVE),
                                                  MB_OK | MB_ICONEXCLAMATION);
                                    continue;
                                }

                                if (criteriaPtr != NULL && Configuration.CnfrmCopyMoveOptionsNS) // file systems do not support options from the Copy/Move dialog
                                {
                                    MSGBOXEX_PARAMS params;
                                    memset(&params, 0, sizeof(params));
                                    params.HParent = HWindow;
                                    params.Flags = MB_OK | MB_ICONINFORMATION | MSGBOXEX_HINT;
                                    params.Caption = LoadStr(IDS_INFOTITLE);
                                    params.Text = LoadStr(IDS_MOVECOPY_OPTIONS_NOTSUPPORTED);
                                    params.CheckBoxText = LoadStr(IDS_MOVECOPY_OPTIONS_NOTSUPPORTED_AGAIN);
                                    int dontShow = !Configuration.CnfrmCopyMoveOptionsNS;
                                    params.CheckBoxValue = &dontShow;
                                    SalMessageBoxEx(&params);
                                    Configuration.CnfrmCopyMoveOptionsNS = !dontShow;
                                }

                                // prepare data to enumerate files and directories from the panel
                                CPanelTmpEnumData data;
                                int oneIndex = -1;
                                int selFiles = 0;
                                int selDirs = 0;
                                if (count > 0) // some files are selected
                                {
                                    selFiles = files;
                                    selDirs = count - files;
                                    data.IndexesCount = count;
                                    data.Indexes = indexes; // deallocated via 'indexes'
                                }
                                else // use the focused item
                                {
                                    oneIndex = GetCaretIndex();
                                    if (oneIndex >= Dirs->Count)
                                        selFiles = 1;
                                    else
                                        selDirs = 1;
                                    data.IndexesCount = 1;
                                    data.Indexes = &oneIndex; // not deallocated
                                }
                                data.CurrentIndex = 0;
                                data.ZIPPath = GetZIPPath();
                                data.Dirs = Dirs;
                                data.Files = Files;
                                data.ArchiveDir = GetArchiveDir();
                                lstrcpyn(data.WorkPath, GetPath(), MAX_PATH);
                                data.EnumLastDir = NULL;
                                data.EnumLastIndex = -1;

                                // obtain the file-system name
                                char fsName[MAX_PATH];
                                memcpy(fsName, path, (secondPart - path) - 1);
                                fsName[(secondPart - path) - 1] = 0;

                                // lower the thread priority to "normal" so the operation does not overload the machine
                                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);

                                // choose the FS that will perform the operation (order: active, detached, new)
                                BOOL invalidPath = FALSE;
                                BOOL unselect = FALSE;
                                char targetPath[2 * MAX_PATH];
                                CDetachedFSList* list = MainWindow->DetachedFSList;
                                int i;
                                for (i = -1; i < list->Count; i++)
                                {
                                    CPluginFSInterfaceEncapsulation* fs = NULL;
                                    if (i == -1) // first try the active FS in the target panel
                                    {
                                        if (target->Is(ptPluginFS))
                                            fs = target->GetPluginFS();
                                    }
                                    else
                                        fs = list->At(i); // then detached FS

                                    int fsNameIndex;
                                    if (fs != NULL && fs->NotEmpty() &&                          // interface is valid
                                        fs->IsFSNameFromSamePluginAsThisFS(fsName, fsNameIndex)) // the FS name comes from the same plugin (otherwise there's no point in trying)
                                    {
                                        BOOL invalidPathOrCancel;
                                        lstrcpyn(targetPath, path, 2 * MAX_PATH); // risk of exceeding 2 * MAX_PATH
                                        // convert the path to internal format
                                        fs->GetPluginInterfaceForFS()->ConvertPathToInternal(fsName, fsNameIndex,
                                                                                             targetPath + strlen(fsName) + 1);
                                        if (fs->CopyOrMoveFromDiskToFS(type == atCopy, 2, fs->GetPluginFSName(),
                                                                       HWindow, GetPath(), PanelEnumDiskSelection, &data,
                                                                       selFiles, selDirs, targetPath, &invalidPathOrCancel))
                                        {
                                            unselect = !invalidPathOrCancel;
                                            break; // done
                                        }
                                        else // error
                                        {
                                            // before the next use we must reset it (so it enumerates from the beginning again)
                                            data.Reset();

                                            if (invalidPathOrCancel)
                                            {
                                                // convert the path to external format (before displaying it in the dialog)
                                                PluginFSConvertPathToExternal(targetPath);
                                                strcpy(path, targetPath);
                                                invalidPath = TRUE;
                                                break; // return to the Copy/Move dialog
                                            }
                                            // trying another FS
                                        }
                                    }
                                }
                                if (i == list->Count) // neither the active nor the detached FS could handle it, so create a new FS
                                {
                                    int index;
                                    int fsNameIndex;
                                    if (Plugins.IsPluginFS(fsName, index, fsNameIndex)) // determine the plugin index
                                    {
                                        // obtain the plugin with the FS
                                        CPluginData* plugin = Plugins.Get(index);
                                        if (plugin != NULL)
                                        {
                                            // open a new FS
                                            // load the plugin before obtaining DLLName, Version and plugin interfaces
                                            CPluginFSInterfaceAbstract* auxFS = plugin->OpenFS(fsName, fsNameIndex);
                                            CPluginFSInterfaceEncapsulation pluginFS(auxFS, plugin->DLLName, plugin->Version,
                                                                                     plugin->GetPluginInterfaceForFS()->GetInterface(),
                                                                                     plugin->GetPluginInterface()->GetInterface(),
                                                                                     fsName, fsNameIndex, -1, 0, plugin->BuiltForVersion);
                                            if (pluginFS.NotEmpty())
                                            {
                                                Plugins.SetWorkingPluginFS(&pluginFS);
                                                BOOL invalidPathOrCancel;
                                                lstrcpyn(targetPath, path, 2 * MAX_PATH); // risk of exceeding 2 * MAX_PATH
                                                // convert the path to internal format
                                                pluginFS.GetPluginInterfaceForFS()->ConvertPathToInternal(fsName, fsNameIndex,
                                                                                                          targetPath + strlen(fsName) + 1);
                                                if (pluginFS.CopyOrMoveFromDiskToFS(type == atCopy, 2,
                                                                                    pluginFS.GetPluginFSName(),
                                                                                    HWindow, GetPath(),
                                                                                    PanelEnumDiskSelection, &data,
                                                                                    selFiles, selDirs, targetPath,
                                                                                    &invalidPathOrCancel))
                                                { // done/cancel
                                                    unselect = !invalidPathOrCancel;
                                                }
                                                else // syntax error or plugin error
                                                {
                                                    if (invalidPathOrCancel)
                                                    {
                                                        // convert the path to external format (before displaying it in the dialog)
                                                        PluginFSConvertPathToExternal(targetPath);
                                                        strcpy(path, targetPath);
                                                        invalidPath = TRUE; // we must return to the Copy/Move dialog
                                                    }
                                                    else // plugin error (new FS, but it returns "requested operation cannot be performed on this FS")
                                                    {
                                                        TRACE_E("CopyOrMoveFromDiskToFS on new (empty) FS may not return error 'unable to process operation'.");
                                                    }
                                                }

                                                pluginFS.ReleaseObject(HWindow);
                                                plugin->GetPluginInterfaceForFS()->CloseFS(pluginFS.GetInterface());
                                                Plugins.SetWorkingPluginFS(NULL);
                                            }
                                            else
                                                TRACE_E("Plugin has refused to open FS (maybe it even does not start).");
                                        }
                                        else
                                            TRACE_E("Unexpected situation in CFilesWindow::FilesAction() - unable to work with plugin.");
                                    }
                                    else
                                    {
                                        TRACE_E("Unexpected situation in CFilesWindow::FilesAction() - file-system " << fsName << " was not found.");
                                    }
                                }

                                // raise the thread's priority again, the operation has finished
                                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
                                SetCurrentDirectoryToSystem(); // in any case restore the current directory as well

                                if (invalidPath)
                                    continue; // back to the copy/move dialog

                                if (unselect) // deselect files/directories in the panel
                                {
                                    SetSel(FALSE, -1, TRUE);                        // explicit redraw
                                    PostMessage(HWindow, WM_USER_SELCHANGED, 0, 0); // sel-change notify
                                }

                                if (indexes != NULL)
                                    delete[] (indexes);
                                //---  if any Salamander window is active, suspend mode ends
                                EndStopRefresh();
                                EndSuspendMode();
                                FilesActionInProgress = FALSE;
                                return;
                            }
                        }
                    }
                }
            }
            break;
        }

        case atDelete:
        {
            if (Configuration.CnfrmFileDirDel && recycle != 1)
            {                                                                                                           // ask only if requested and if we don't use the SHFileOperation API for deletion
                HICON hIcon = (HICON)HANDLES(LoadImage(Shell32DLL, MAKEINTRESOURCE(WindowsVistaAndLater ? 16777 : 161), // delete icon
                                                       IMAGE_ICON, 32, 32, IconLRFlags));
                int myRes = CMessageBox(HWindow, MSGBOXEX_YESNO | MSGBOXEX_ESCAPEENABLED | MSGBOXEX_SILENT,
                                        LoadStr(IDS_CONFIRM_DELETE_TITLE), &str, NULL,
                                        NULL, hIcon, 0, NULL, NULL, NULL, NULL)
                                .Execute();
                HANDLES(DestroyIcon(hIcon));
                res = (myRes == IDYES ? IDOK : IDCANCEL);
                UpdateWindow(MainWindow->HWindow);
            }
            else
                res = IDOK;
            break;
        }

        case atCountSize:
            res = IDOK;
            break;

        case atChangeCase:
        {
            CChangeCaseDlg dlg(HWindow, SelectionContainsDirectory());
            res = (int)dlg.Execute();
            UpdateWindow(MainWindow->HWindow);
            changeCaseData.FileNameFormat = dlg.FileNameFormat;
            changeCaseData.Change = dlg.Change;
            changeCaseData.SubDirs = dlg.SubDirs;
            break;
        }
        }
        if (res == IDOK && // begin disk operations
            CheckPath(TRUE) == ERROR_SUCCESS)
        {
            if (type == atDelete && recycle == 1)
            {
                if (DeleteThroughRecycleBin(indexes, count, f))
                {
                    SetSel(FALSE, -1, TRUE);                        // explicit redraw
                    PostMessage(HWindow, WM_USER_SELCHANGED, 0, 0); // sel-change notify
                    UpdateWindow(MainWindow->HWindow);
                }

                //---  refresh of directories that are not auto-refreshed
                // change in the directory displayed in the panel and its subdirectories
                MainWindow->PostChangeOnPathNotification(GetPath(), TRUE);
            }
            else
            {
                COperations* script;
                if (type == atCopy || type == atMove)
                {
                    if (count <= 1)
                    {
                        char format[300];
                        sprintf(format, LoadStr(type == atCopy ? IDS_COPYDLGTITLE : IDS_MOVEDLGTITLE), expanded);
                        sprintf(subject, format, formatedFileName);
                    }
                    else
                        sprintf(subject, LoadStr(type == atCopy ? IDS_COPYDLGTITLE : IDS_MOVEDLGTITLE), expanded);
                    script = new COperations(1000, 500, DupStr(subject), DupStr(GetPath()), DupStr(path));
                }
                else
                    script = new COperations(1000, 500, NULL, NULL, NULL);
                if (script == NULL)
                    TRACE_E(LOW_MEMORY);
                else
                {
                    const char* caption;
                    switch (type)
                    {
                    case atCopy:
                    {
                        caption = LoadStr(IDS_COPY);
                        script->ShowStatus = TRUE;
                        script->IsCopyOperation = TRUE;
                        script->IsCopyOrMoveOperation = TRUE;
                        break;
                    }

                    case atMove:
                    {
                        BOOL sameRootPath = HasTheSameRootPath(GetPath(), path);
                        script->SameRootButDiffVolume = sameRootPath && !HasTheSameRootPathAndVolume(GetPath(), path);
                        script->ShowStatus = !sameRootPath || script->SameRootButDiffVolume;
                        script->IsCopyOperation = FALSE;
                        script->IsCopyOrMoveOperation = TRUE;
                        caption = LoadStr(IDS_MOVE);
                        break;
                    }

                    case atDelete:
                        caption = LoadStr(IDS_DELETE);
                        break;
                    case atChangeCase:
                        caption = LoadStr(IDS_CHANGECASE);
                        break;
                    default:
                        caption = "";
                    }
                    if (criteriaPtr != NULL && criteriaPtr->UseSpeedLimit)
                        script->SetSpeedLimit(TRUE, criteriaPtr->SpeedLimit);
                    char captionBuf[50];
                    lstrcpyn(captionBuf, caption, 50); // otherwise the LoadStr buffer gets overwritten before being copied to the dialog's local buffer
                    caption = captionBuf;
                    HWND hFocusedWnd = GetFocus();
                    CreateSafeWaitWindow(LoadStr(IDS_ANALYSINGDIRTREEESC), NULL, 1000, TRUE, MainWindow->HWindow);
                    MainWindow->StartAnimate(); // example of  its usage
                    EnableWindow(MainWindow->HWindow, FALSE);

                    HCURSOR oldCur = SetCursor(LoadCursor(NULL, IDC_WAIT));

                    script->InvertRecycleBin = invertRecycleBin;
                    script->CanUseRecycleBin = canUseRecycleBin;

                    char* auxTargetPath = NULL;
                    if (type == atCopy || type == atMove)
                        auxTargetPath = path;
                    DWORD moveError = ERROR_SUCCESS;
                    UnicodeDirectoryMovePlan movePlan = UnicodeDirectoryMovePlan::UseLegacy;
                    if (!moveRoot.empty() && criteriaPtr == NULL && mask != NULL && strcmp(mask, "*.*") == 0)
                    {
                        GetAsyncKeyState(VK_ESCAPE);
                        movePlan = PrepareUnicodeDirectoryMove(
                            script, moveRoot, path, moveRootIdentity,
                            []() -> bool { return UserWantsToCancelSafeWaitWindow() != FALSE; },
                            moveError);
                    }
                    BOOL res2 = movePlan == UnicodeDirectoryMovePlan::Ready;
                    if (movePlan == UnicodeDirectoryMovePlan::UseLegacy)
                        res2 = BuildScriptMain(script, type, auxTargetPath, mask, count, indexes,
                                               f, NULL, &changeCaseData, countSizeMode != 0,
                                               criteriaPtr);
                    else if (!res2 && moveError != ERROR_CANCELLED)
                        MessageBoxW(HWindow, GetErrorTextW(moveError),
                                    L"Unicode directory transfer", MB_OK | MB_ICONWARNING);
                    // if there's nothing to do, don't show the progress dialog
                    BOOL emptyScript = script->Count == 0 && type != atCountSize;

                    // swapped to allow activation of the main window (must not be disabled), otherwise it switches to another app
                    EnableWindow(MainWindow->HWindow, TRUE);
                    DestroySafeWaitWindow();
                    if (type == atCountSize) // additional directory sizes have been calculated
                    {
                        // perform sorting if counting was done across multiple selected directories or all directories
                        if (((countSizeMode == 0 && dirs > 1) || countSizeMode == 2) && SortType == stSize)
                        {
                            ChangeSortType(stSize, FALSE, TRUE);
                        }

                        //            DirectorySizesHolder.Store(this); // store directory names and sizes

                        RefreshListBox(-1, -1, FocusedIndex, FALSE, FALSE); // recalculate column widths
                    }

                    // if Salamander is active, call SetFocus on the remembered window (SetFocus does not work
                    // when the main window is disabled - after deactivating/activating the disabled main window the active panel
                    // does not have focus)
                    HWND hwnd = GetForegroundWindow();
                    while (hwnd != NULL && hwnd != MainWindow->HWindow)
                        hwnd = GetParent(hwnd);
                    if (hwnd == MainWindow->HWindow)
                        SetFocus(hFocusedWnd);

                    SetCursor(oldCur);

                    BOOL cancel = FALSE;
                    if (!emptyScript && res2 && (type == atCopy || type == atMove))
                    {
                        BOOL occupiedSpTooBig = script->OccupiedSpace != CQuadWord(0, 0) &&
                                                script->BytesPerCluster != 0 && // we have disk information
                                                script->OccupiedSpace > script->FreeSpace &&
                                                !IsSambaDrivePath(path); // Samba returns incorrect cluster size, so we can only rely on TotalFileSize

                        if (occupiedSpTooBig ||
                            script->BytesPerCluster != 0 && // we have disk information
                                script->TotalFileSize > script->FreeSpace)
                        {
                            char buf1[50];
                            char buf2[50];
                            char buf3[200];
                            sprintf(buf3, LoadStr(IDS_NOTENOUGHSPACE),
                                    NumberToStr(buf1, occupiedSpTooBig ? script->OccupiedSpace : script->TotalFileSize),
                                    NumberToStr(buf2, script->FreeSpace));
                            cancel = SalMessageBox(HWindow, buf3,
                                                   caption, MB_YESNO | MB_ICONQUESTION | MSGBOXEX_ESCAPEENABLED) != IDYES;
                        }
                    }

                    if (!cancel)
                    {
                        // prepare refresh of directories that are not auto-refreshed
                        if (!emptyScript && type != atCountSize)
                        {
                            if (type == atDelete || type == atChangeCase || type == atMove)
                            {
                                // change in the directory displayed in the panel and its subdirectories
                                script->SetWorkPath1(GetPath(), TRUE);
                            }
                            if (type == atCopy)
                            {
                                // change in the target directory and its subdirectories
                                script->SetWorkPath1(path, TRUE);
                            }
                            if (type == atMove)
                            {
                                // change in the target directory and its subdirectories
                                script->SetWorkPath2(path, TRUE);
                            }
                        }

                        if (!emptyScript &&
                            (!res2 || type == atCountSize ||
                             !StartProgressDialog(script, caption, NULL, NULL)))
                        {
                            if (res2 && type == atCountSize && countSizeMode == 0)
                            {
                                CSizeResultsDlg result(MainWindow->HWindow, script->TotalSize,
                                                       script->CompressedSize, script->OccupiedSpace,
                                                       script->FilesCount, script->DirsCount,
                                                       &script->Sizes);
                                result.Execute();
                            }
                            else
                                UpdateWindow(MainWindow->HWindow);
                            if (!script->IsGood())
                                script->ResetState();
                            FreeScript(script);
                        }
                        else // clear the selected index
                        {
                            if (res2)
                            {
                                SetSel(FALSE, -1, TRUE);                        // explicit redraw
                                PostMessage(HWindow, WM_USER_SELCHANGED, 0, 0); // sel-change notify
                            }
                            if (!emptyScript && nextFocus[0] != 0)
                            {
                                strcpy(NextFocusName, nextFocus);
                                DontClearNextFocusName = TRUE;
                                if (type == atCopy && copyToExistingDir)
                                { // when copying to a directory, it is necessary (RefreshDirectory might not happen)
                                    PostMessage(HWindow, WM_USER_DONEXTFOCUS, 0, 0);
                                }
                            }
                            if (emptyScript) // if the script is empty we must deallocate it
                            {
                                if (!script->IsGood())
                                    script->ResetState();
                                FreeScript(script);
                            }
                            UpdateWindow(MainWindow->HWindow);
                        }
                    }
                    else
                    {
                        if (!script->IsGood())
                            script->ResetState();
                        FreeScript(script);
                    }
                    MainWindow->StopAnimate(); // example of its usage
                }
            }
        }
        //---
        if (indexes != NULL)
            delete[] (indexes);
        //---  if any Salamander window is active, suspend mode ends
        EndStopRefresh();
        EndSuspendMode();
        FilesActionInProgress = FALSE;
    }
}

// extracts all subdirectories from the 'path' directory and calls itself recursively
// adds files to MAPI
// returns TRUE if everything succeeded; otherwise returns FALSE
BOOL EmailFilesAddDirectory(CSimpleMAPI* mapi, const char* path, BOOL* errGetFileSizeOfLnkTgtIgnAll)
{
    WIN32_FIND_DATA file;
    char myPath[MAX_PATH + 4];
    int l = (int)strlen(path);
    memmove(myPath, path, l);
    if (myPath[l - 1] != '\\')
        myPath[l++] = '\\';
    char* name = myPath + l;
    strcpy(name, "*");
    HANDLE find = HANDLES_Q(FindFirstFile(myPath, &file));
    if (find == INVALID_HANDLE_VALUE)
    {
        DWORD err = GetLastError();
        if (err != ERROR_FILE_NOT_FOUND && err != ERROR_NO_MORE_FILES)
        {
            char text[2 * MAX_PATH + 100];
            sprintf(text, LoadStr(IDS_CANNOTREADDIR), path, GetErrorText(err));
            if (SalMessageBox(MainWindow->HWindow, text, LoadStr(IDS_ERRORTITLE),
                              MB_OKCANCEL | MB_ICONEXCLAMATION) == IDCANCEL)
            {
                SetCursor(LoadCursor(NULL, IDC_WAIT));
                return FALSE; // user wants to quit
            }
            SetCursor(LoadCursor(NULL, IDC_WAIT));
        }
        return TRUE; // user wants to continue
    }
    BOOL ok = TRUE;
    do
    {
        if (file.cFileName[0] != 0 &&
            (file.cFileName[0] != '.' ||
             (file.cFileName[1] != 0 && (file.cFileName[1] != '.' || file.cFileName[2] != 0))))
        {
            strcpy(name, file.cFileName);
            if (file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            {
                if (!EmailFilesAddDirectory(mapi, myPath, errGetFileSizeOfLnkTgtIgnAll))
                {
                    ok = FALSE;
                    break;
                }
            }
            else
            {
                // links: size == 0, the file size must be obtained additionally via GetLinkTgtFileSize()
                BOOL cancel = FALSE;
                CQuadWord size(file.nFileSizeLow, file.nFileSizeHigh);
                if ((file.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0 &&
                    !GetLinkTgtFileSize(MainWindow->HWindow, myPath, NULL, &size, &cancel, errGetFileSizeOfLnkTgtIgnAll))
                {
                    size.Set(file.nFileSizeLow, file.nFileSizeHigh);
                }
                if (cancel || !mapi->AddFile(myPath, &size))
                {
                    ok = FALSE;
                    break;
                }
            }
        }
    } while (FindNextFile(find, &file));
    HANDLES(FindClose(find));
    return ok;
}

// gets the selection from the panel and processes all items:
// if it is a directory, calls EmailFilesAddDirectory for it
// if it is a file, adds it to MAPI
// if everything succeeds, creates the email
void CFilesWindow::EmailFiles()
{
    CALL_STACK_MESSAGE1("CFilesWindow::EmailFiles()");
    if (Dirs->Count + Files->Count == 0)
        return;
    if (!Is(ptDisk))
        return;

    BeginStopRefresh(); // the snooper takes a break

    if (!FilesActionInProgress)
    {
        FilesActionInProgress = TRUE;

        CSimpleMAPI* mapi = new CSimpleMAPI;
        if (mapi != NULL)
        {
            if (mapi->Init(HWindow))
            {
                BOOL send = TRUE;
                int selCount = GetSelCount();
                int alloc = (selCount == 0 ? 1 : selCount);

                int* indexes;
                indexes = new int[alloc];
                if (indexes == NULL)
                {
                    TRACE_E(LOW_MEMORY);
                }
                else
                {
                    HCURSOR oldCur = SetCursor(LoadCursor(NULL, IDC_WAIT));

                    if (selCount > 0)
                        GetSelItems(selCount, indexes);
                    else
                        indexes[0] = GetCaretIndex();

                    CFileData* f;
                    char path[MAX_PATH];
                    int l = (int)strlen(GetPath());
                    memmove(path, GetPath(), l);
                    if (path[l - 1] != '\\')
                        path[l++] = '\\';
                    char* name = path + l;
                    BOOL errGetFileSizeOfLnkTgtIgnAll = FALSE;
                    for (int i = 0; i < alloc; i++)
                    {
                        if (indexes[i] >= 0 && indexes[i] < Dirs->Count + Files->Count)
                        {
                            BOOL isDir = indexes[i] < Dirs->Count;
                            f = (indexes[i] < Dirs->Count) ? &Dirs->At(indexes[i]) : &Files->At(indexes[i] - Dirs->Count);
                            strcpy(name, f->Name);
                            if (isDir)
                            {
                                if (!EmailFilesAddDirectory(mapi, path, &errGetFileSizeOfLnkTgtIgnAll))
                                {
                                    send = FALSE;
                                    break;
                                }
                            }
                            else
                            {
                                // links: f->Size == 0, file size must be obtained additionally via GetLinkTgtFileSize()
                                BOOL cancel = FALSE;
                                CQuadWord size = f->Size;
                                if ((f->Attr & FILE_ATTRIBUTE_REPARSE_POINT) != 0 &&
                                    !GetLinkTgtFileSize(HWindow, path, NULL, &size, &cancel, &errGetFileSizeOfLnkTgtIgnAll))
                                {
                                    size = f->Size;
                                }
                                if (cancel || !mapi->AddFile(path, &size))
                                {
                                    send = FALSE;
                                    break;
                                }
                            }
                        }
                    }
                    delete[] (indexes);
                    SetCursor(oldCur);
                }
                if (send && mapi->GetFilesCount() == 0)
                {
                    // no file to send; display information and exit
                    SalMessageBox(HWindow, LoadStr(IDS_WANTEMAIL_NOFILE), LoadStr(IDS_INFOTITLE),
                                  MB_OK | MB_ICONINFORMATION);
                    send = FALSE;
                }
                if (send)
                {
                    int ret = IDYES;
                    BOOL dontShow = !Configuration.CnfrmSendEmail;
                    if (!dontShow)
                    {
                        char expanded[200];
                        char totalSize[100];
                        char text[300];
                        ExpandPluralFilesDirs(expanded, 200, mapi->GetFilesCount(), 0, epfdmNormal, FALSE);
                        CQuadWord size;
                        mapi->GetTotalSize(&size);
                        PrintDiskSize(totalSize, size, 0);
                        sprintf(text, LoadStr(IDS_CONFIRM_EMAIL), expanded, totalSize);

                        MSGBOXEX_PARAMS params;
                        memset(&params, 0, sizeof(params));
                        params.HParent = HWindow;
                        params.Flags = MSGBOXEX_YESNO | MSGBOXEX_ESCAPEENABLED | MSGBOXEX_ICONQUESTION | MSGBOXEX_SILENT | MSGBOXEX_HINT;
                        params.Caption = LoadStr(IDS_QUESTION);
                        params.Text = text;
                        params.CheckBoxText = LoadStr(IDS_DONTSHOWAGAINSE);
                        params.CheckBoxValue = &dontShow;
                        ret = SalMessageBoxEx(&params);
                        Configuration.CnfrmSendEmail = !dontShow;
                    }
                    if (ret == IDYES)
                    {
                        SimpleMAPISendMail(mapi); // own thread; handles destruction of the 'mapi' object
                    }
                    else
                        delete mapi;
                }
                else
                    delete mapi;
            }
            else
                delete mapi;
        }
        else
            TRACE_E(LOW_MEMORY);
        FilesActionInProgress = FALSE;
    }
    EndStopRefresh(); // the snooper starts again now
}

BOOL CFilesWindow::OpenFocusedInOtherPanel(BOOL activate)
{
    CFilesWindow* otherPanel = (this == MainWindow->LeftPanel) ? MainWindow->RightPanel : MainWindow->LeftPanel;
    if (otherPanel == NULL)
        return FALSE;

    // allow opening the parent directory
    //  if (FocusedIndex == 0 && FocusedIndex < Dirs->Count &&
    //      strcmp(Dirs->At(0).Name, "..") == 0) return FALSE;   // do not consider the parent directory
    if (FocusedIndex < 0 || FocusedIndex >= Files->Count + Dirs->Count)
        return FALSE; // ignore invalid index

    char buff[2 * MAX_PATH];
    buff[0] = 0;

    CFileData* file = (FocusedIndex < Dirs->Count) ? &Dirs->At(FocusedIndex) : &Files->At(FocusedIndex - Dirs->Count);

    if (Is(ptDisk) || Is(ptZIPArchive))
    {
        GetGeneralPath(buff, 2 * MAX_PATH);
        BOOL nethoodPath = FALSE;
        if (FocusedIndex == 0 && 0 < Dirs->Count && strcmp(Dirs->At(0).Name, "..") == 0 &&
            IsUNCRootPath(buff)) // up-dir on a UNC root path => switch to Nethood
        {
            char* s = buff + 2;
            while (*s != 0 && *s != '\\')
                s++;
            CPluginData* nethoodPlugin = NULL;
            char doublePath[2 * MAX_PATH];
            if (*s == '\\' && Plugins.GetFirstNethoodPluginFSName(doublePath, &nethoodPlugin))
            {
                nethoodPath = TRUE;
                *s = 0;
                int len = (int)strlen(doublePath);
                memmove(buff + len + 1, buff, strlen(buff) + 1);
                memcpy(buff, doublePath, len);
                buff[len] = ':';
            }
        }
        if (!nethoodPath)
        {
            SalPathAddBackslash(buff, 2 * MAX_PATH);
            int l = (int)strlen(buff);
            lstrcpyn(buff + l, file->Name, 2 * MAX_PATH - l);
        }
    }
    else if (Is(ptPluginFS) && GetPluginFS()->NotEmpty())
    {
        strcpy(buff, GetPluginFS()->GetPluginFSName());
        strcat(buff, ":");
        int l = (int)strlen(buff);
        int isDir;
        if (FocusedIndex == 0 && 0 < Dirs->Count && strcmp(Dirs->At(0).Name, "..") == 0)
            isDir = 2;
        else
            isDir = (FocusedIndex < Dirs->Count ? 1 : 0);
        if (!GetPluginFS()->GetFullName(*file, isDir, buff + l, 2 * MAX_PATH - l))
            buff[0] = 0;
    }

    if (buff[0] != 0)
    {
        int failReason;
        BOOL ret = otherPanel->ChangeDir(buff, -1, NULL, 3 /* change-dir */, &failReason, FALSE);
        if (activate && this == MainWindow->GetActivePanel())
        {
            if (ret || (failReason == CHPPFR_SUCCESS ||
                        failReason == CHPPFR_SHORTERPATH ||
                        failReason == CHPPFR_FILENAMEFOCUSED))
            {
                // if the path changed in the other panel, activate the panel
                MainWindow->ChangePanel();
                return TRUE;
            }
        }
    }
    return FALSE;
}

void CFilesWindow::ChangePathToOtherPanelPath()
{
    CFilesWindow* panel = (this == MainWindow->LeftPanel) ? MainWindow->RightPanel : MainWindow->LeftPanel;
    if (panel == NULL)
        return;

    if (panel->Is(ptDisk))
    {
        ChangePathToDisk(HWindow, panel->GetPath());
    }
    else
    {
        if (panel->Is(ptZIPArchive))
        {
            if (panel->HasUnicodeArchivePanel())
            {
                std::wstring path;
                if (panel->GetUnicodeArchiveDirectory(path) == ERROR_SUCCESS)
                    ChangePathToArchive(panel->GetZIPArchive(), "", -1, NULL,
                                        FALSE, NULL, TRUE, NULL, FALSE, FALSE, FALSE, &path);
            }
            else
                ChangePathToArchive(panel->GetZIPArchive(), panel->GetZIPPath());
        }
        else
        {
            if (panel->Is(ptPluginFS))
            {
                char path[2 * MAX_PATH];
                lstrcpyn(path, panel->GetPluginFS()->GetPluginFSName(), MAX_PATH - 1);
                strcat(path, ":");
                if (panel->GetPluginFS()->GetCurrentPath(path + strlen(path)))
                    ChangeDir(path, -1, NULL, 3 /*change-dir*/, NULL, FALSE);
            }
        }
    }
}

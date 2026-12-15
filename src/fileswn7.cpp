// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
// CommentsTranslationProject: TRANSLATED

#include "precomp.h"

#include <vector>

#include "cfgdlg.h"
#include "mainwnd.h"
#include "plugins.h"
#include "fileswnd.h"
#include "dialogs.h"
#include "zip.h"
#include "pack.h"
#include "common/win32_unicode_panel_name.h"
#include "common/utf16_disk_path.h"
// Pin the native directory chain before opening the exact selected file.
#pragma push_macro("new")
#undef new
#include "plugins/7zip/mutation_parents.h"
#pragma pop_macro("new")

//
// ****************************************************************************
// CFilesWindow
//

CPanelTmpEnumData::CPanelTmpEnumData()
{
    Indexes = NULL;
    CurrentIndex = 0;
    IndexesCount = 0;
    ZIPPath.clear();
    Dirs = NULL;
    Files = NULL;
    ArchiveDir = NULL;
    WorkPath[0] = 0;
    EnumLastDir = NULL;
    EnumLastIndex = 0;
    EnumLastPath.clear();
    EnumTmpFileName.clear();
    DiskDirectoryTree = NULL;
    EnumLastDosPath[0] = 0;
    EnumTmpDosFileName[0] = 0;
    FilesCountReturnedFromWP = 0;
}

CPanelTmpEnumData::~CPanelTmpEnumData()
{
    if (DiskDirectoryTree != NULL)
        delete DiskDirectoryTree;
}

void CPanelTmpEnumData::Reset()
{
    CurrentIndex = 0;
    EnumLastDir = NULL;
    EnumLastIndex = -1;
    EnumLastPath.clear();
    EnumTmpFileName.clear();
    EnumLastDosPath[0] = 0;
    EnumTmpDosFileName[0] = 0;
    FilesCountReturnedFromWP = 0;
}

static const char* PanelSalEnumSelectionImpl(int enumFiles, const char** dosName, BOOL* isDir, CQuadWord* size,
                                   const CFileData** fileData, void* param, HWND parent, int* errorOccured)
{
    SLOW_CALL_STACK_MESSAGE2("_PanelSalEnumSelection(%d, , , , , , ,)", enumFiles);
    CPanelTmpEnumData* data = (CPanelTmpEnumData*)param;
    if (dosName != NULL)
        *dosName = NULL;
    if (isDir != NULL)
        *isDir = FALSE;
    if (size != NULL)
        *size = CQuadWord(0, 0);
    if (fileData != NULL)
        *fileData = NULL;

    if (enumFiles == -1)
    {
        data->Reset();
        return NULL;
    }

    static char errText[1000];
    const char* curZIPPath;
    if (data->DiskDirectoryTree == NULL)
        curZIPPath = data->ZIPPath.c_str();
    else
        curZIPPath = "";

    const bool extendedArchive = !data->DiskDirectoryTree && data->ArchiveDir &&
                                 data->ArchiveDir->HasExtendedArchivePaths();
    const size_t archivePrefix = strlen(curZIPPath) + (*curZIPPath ? 1 : 0);

ENUM_NEXT:

    if (data->CurrentIndex >= data->IndexesCount)
        return NULL;
    if (enumFiles == 0)
    {
        int i = data->Indexes[data->CurrentIndex++];
        BOOL localIsDir = i < data->Dirs->Count;
        if (isDir != NULL)
            *isDir = localIsDir;
        CFileData* f = &(localIsDir ? data->Dirs->At(i) : data->Files->At(i - data->Dirs->Count));
        if (localIsDir)
        {
            if (size != NULL)
                *size = data->ArchiveDir->GetDirSize(data->ZIPPath.c_str(), f->Name);
        }
        else
        {
            if (size != NULL)
                *size = f->Size;
            data->FilesCountReturnedFromWP++; // just in case someone changes 'enumFiles' between 0 and 3
        }
        if (fileData != NULL)
            *fileData = f;
        return f->Name;
    }
    else
    {
        if (data->EnumLastDir == NULL) // the directory needs to be "opened"
        {
            int i = data->Indexes[data->CurrentIndex];
            BOOL localIsDir = i < data->Dirs->Count;
            if (isDir != NULL)
                *isDir = localIsDir;
            CFileData* f = &(localIsDir ? data->Dirs->At(i) : data->Files->At(i - data->Dirs->Count));
            if (localIsDir)
            {
                int zipPathLen = (int)strlen(curZIPPath);
                if ((extendedArchive ? f->NameLen :
                        zipPathLen + (zipPathLen > 0 ? 1 : 0) + f->NameLen) >= MAX_PATH)
                { // path is too long
                    if (errorOccured != NULL)
                        *errorOccured = SALENUM_ERROR;
                    _snprintf_s(errText, _TRUNCATE, LoadStr(IDS_NAMEISTOOLONG), f->Name, curZIPPath);
                    if (extendedArchive)
                    {
                        if (parent != NULL)
                            SalMessageBox(parent, errText, LoadStr(IDS_ERRORTITLE), MB_OK | MB_ICONEXCLAMATION);
                        if (errorOccured != NULL)
                            *errorOccured = SALENUM_CANCEL;
                        data->CurrentIndex = data->IndexesCount;
                        return NULL; // never silently skip part of an extended selection
                    }
                    if (parent != NULL &&
                        SalMessageBox(parent, errText, LoadStr(IDS_ERRORTITLE),
                                      MB_OKCANCEL | MB_ICONEXCLAMATION) == IDCANCEL)
                    {
                        if (errorOccured != NULL)
                            *errorOccured = SALENUM_CANCEL;
                        return NULL; // cancel, we are done
                    }
                    data->CurrentIndex++; // skip the directory with a long name and continue with another directory or file
                    goto ENUM_NEXT;
                }
                else
                {
                    data->EnumLastPath.assign(curZIPPath);
                    if (zipPathLen > 0)
                        data->EnumLastPath += '\\';
                    data->EnumLastPath += f->Name;
                    if (data->DiskDirectoryTree != NULL)
                    { // if EnumLastDosPath is used, zipPathLen will be 0
                        strcpy(data->EnumLastDosPath, (f->DosName == NULL) ? f->Name : f->DosName);
                    }
                    if (data->DiskDirectoryTree == NULL)
                        data->EnumLastDir = data->ArchiveDir;
                    else
                        data->EnumLastDir = data->DiskDirectoryTree;
                    data->EnumLastDir = data->EnumLastDir->GetSalamanderDir(data->EnumLastPath.c_str(), TRUE);
                    if (data->EnumLastDir == NULL)
                        return NULL; // most likely the ".." directory, otherwise an unexpected error
                    data->EnumLastIndex = 0;
                    goto FIND_NEXT;
                }
            }
            else
            {
                if (size != NULL)
                {
                    *size = f->Size;
                    if (enumFiles == 3 && data->DiskDirectoryTree != NULL && (f->Attr & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
                    { // the determined size of the target file for the link must be taken from data->DiskDirectoryTree
                        CFileData const* f2 = data->DiskDirectoryTree->GetFile(data->FilesCountReturnedFromWP);
                        if (f2 != NULL && strcmp(f2->Name, f->Name) == 0) // always true
                            *size = f2->Size;
                        else
                        {
                            TRACE_E("_PanelSalEnumSelection(): unexpected situation: file \"" << f->Name << "\" not found or different in data->DiskDirectoryTree");
                        }
                    }
                }
                data->CurrentIndex++;
                if (data->DiskDirectoryTree != NULL)
                {
                    if (dosName != NULL)
                        *dosName = (f->DosName == NULL) ? f->Name : f->DosName;
                }
                if (fileData != NULL)
                    *fileData = f;
                data->FilesCountReturnedFromWP++;
                return f->Name;
            }
        }
        else
        {
            data->EnumLastIndex++; // move to the next item

        FIND_NEXT: // find the next file in the tree

            while (1)
            {
                if (data->EnumLastDir->IsDirectory(data->EnumLastIndex)) // directory -> descend
                {
                    CFileData* f = data->EnumLastDir->GetDirEx(data->EnumLastIndex);
                    const size_t pathLength = data->EnumLastPath.size();
                    BOOL tooLong1 = extendedArchive
                        ? pathLength < archivePrefix || pathLength - archivePrefix + 1 + f->NameLen >= MAX_PATH
                        : pathLength + 1 + f->NameLen >= MAX_PATH;
                    BOOL tooLong2 = data->DiskDirectoryTree != NULL && strlen(data->EnumLastDosPath) + 1 +
                                                                               (f->DosName == NULL ? f->NameLen : strlen(f->DosName)) >=
                                                                           MAX_PATH;
                    if (tooLong1 || tooLong2)
                    { // path is too long
                        if (errorOccured != NULL)
                            *errorOccured = SALENUM_ERROR;
                        _snprintf_s(errText, _TRUNCATE, LoadStr(IDS_NAMEISTOOLONG),
                                    (tooLong1 || f->DosName == NULL ? f->Name : f->DosName),
                                    (tooLong1 ? data->EnumLastPath.c_str() : data->EnumLastDosPath));
                        if (extendedArchive)
                        {
                            if (parent != NULL)
                                SalMessageBox(parent, errText, LoadStr(IDS_ERRORTITLE), MB_OK | MB_ICONEXCLAMATION);
                            if (errorOccured != NULL)
                                *errorOccured = SALENUM_CANCEL;
                            data->CurrentIndex = data->IndexesCount;
                            return NULL;
                        }
                        if (parent != NULL &&
                            SalMessageBox(parent, errText, LoadStr(IDS_ERRORTITLE),
                                          MB_OKCANCEL | MB_ICONEXCLAMATION) == IDCANCEL)
                        {
                            if (errorOccured != NULL)
                                *errorOccured = SALENUM_CANCEL;
                            return NULL; // cancel, we are done
                        }
                        data->EnumLastIndex++; // skip the directory with a long name and continue with another directory or file (or exit the directory)
                    }
                    else
                    {
                        data->EnumLastPath += '\\';
                        data->EnumLastPath += f->Name;
                        if (data->DiskDirectoryTree != NULL)
                        {
                            strcat(data->EnumLastDosPath, "\\");
                            strcat(data->EnumLastDosPath, (f->DosName == NULL) ? f->Name : f->DosName);
                        }
                        data->EnumLastDir = data->EnumLastDir->GetSalamanderDir(data->EnumLastIndex);
                        data->EnumLastIndex = 0;
                    }
                }
                else
                {
                    if (data->EnumLastDir->IsFile(data->EnumLastIndex)) // file -> found
                    {
                        if (enumFiles == 2)
                            goto ENUM_NEXT; // no files from subdirectories, subdirectories are enough

                        CFileData* f = data->EnumLastDir->GetFileEx(data->EnumLastIndex);
                        int zipPathLen = (int)strlen(curZIPPath);
                        BOOL tooLong1 = data->EnumLastPath.size() - (zipPathLen + (zipPathLen > 0 ? 1 : 0)) +
                                            1 + f->NameLen >=
                                        MAX_PATH;
                        BOOL tooLong2 = data->DiskDirectoryTree != NULL && strlen(data->EnumLastDosPath) + 1 +
                                                                                   (f->DosName == NULL ? f->NameLen : strlen(f->DosName)) >=
                                                                               MAX_PATH;
                        if (tooLong1 || tooLong2)
                        { // path is too long
                            if (errorOccured != NULL)
                                *errorOccured = SALENUM_ERROR;
                            _snprintf_s(errText, _TRUNCATE, LoadStr(IDS_NAMEISTOOLONG),
                                        (tooLong1 || f->DosName == NULL ? f->Name : f->DosName),
                                        (tooLong1 ? data->EnumLastPath.c_str() + zipPathLen + (zipPathLen > 0 ? 1 : 0) : data->EnumLastDosPath));
                            if (extendedArchive)
                            {
                                if (parent != NULL)
                                    SalMessageBox(parent, errText, LoadStr(IDS_ERRORTITLE), MB_OK | MB_ICONEXCLAMATION);
                                if (errorOccured != NULL)
                                    *errorOccured = SALENUM_CANCEL;
                                data->CurrentIndex = data->IndexesCount;
                                return NULL;
                            }
                            if (parent != NULL &&
                                SalMessageBox(parent, errText, LoadStr(IDS_ERRORTITLE),
                                              MB_OKCANCEL | MB_ICONEXCLAMATION) == IDCANCEL)
                            {
                                if (errorOccured != NULL)
                                    *errorOccured = SALENUM_CANCEL;
                                return NULL; // cancel, we are done
                            }
                            data->EnumLastIndex++; // skip the file with a long name and continue with the next file (or exit the directory)
                        }
                        else
                        {
                            if (isDir != NULL)
                                *isDir = FALSE;
                            if (size != NULL)
                                *size = f->Size;
                            data->EnumTmpFileName = data->EnumLastPath.substr(zipPathLen + (zipPathLen > 0 ? 1 : 0));
                            data->EnumTmpFileName += '\\';
                            data->EnumTmpFileName += f->Name;
                            if (data->DiskDirectoryTree != NULL)
                            {
                                strcpy(data->EnumTmpDosFileName, data->EnumLastDosPath); // if used, zipPathLen == 0
                                strcat(data->EnumTmpDosFileName, "\\");
                                strcat(data->EnumTmpDosFileName, (f->DosName == NULL) ? f->Name : f->DosName);
                                if (dosName != NULL)
                                    *dosName = data->EnumTmpDosFileName;
                            }
                            if (fileData != NULL)
                                *fileData = f;
                            return data->EnumTmpFileName.c_str();
                        }
                    }
                    else // we are at the end of a directory -> exit
                    {
                        // split the path into directory and subdirectory
                        const auto slash = data->EnumLastPath.find_last_of('\\');
                        const std::string subDir = data->EnumLastPath.substr(slash == std::string::npos ? 0 : slash + 1);
                        char* subDirDos = NULL;
                        if (data->DiskDirectoryTree != NULL)
                            subDirDos = strrchr(data->EnumLastDosPath, '\\');
                        if (slash != std::string::npos)
                        {
                            data->EnumLastPath.resize(slash);
                            if (data->DiskDirectoryTree != NULL)
                            {
                                if (subDirDos == NULL)
                                {
                                    if (errorOccured != NULL)
                                        *errorOccured = SALENUM_CANCEL;
                                    data->CurrentIndex = data->IndexesCount;
                                    return NULL;
                                }
                                *subDirDos++ = 0;
                            }
                        }
                        else // we have definitely exited the tree
                        {
                            data->EnumLastPath.clear();
                            if (data->DiskDirectoryTree != NULL)
                                subDirDos = data->EnumLastDosPath;
                        }
                        const char* dir = data->EnumLastPath.c_str();
                        // check whether we have already exited the tree
                        if (strlen(dir) == strlen(curZIPPath))
                        {
                            if (fileData != NULL) // find CFileData for the subdirectory that we are exiting
                            {
                                int i = data->Indexes[data->CurrentIndex];
                                if (i < data->Dirs->Count)
                                    *fileData = &data->Dirs->At(i);
                                else
                                    TRACE_E("Unexpected situation in _PanelSalEnumSelection.");
                            }

                            data->CurrentIndex++; // we have already processed this directory
                            data->EnumLastDir = NULL;
                            data->EnumLastIndex = -1;

                            if (isDir != NULL)
                                *isDir = TRUE;
                            if (size != NULL)
                                *size = CQuadWord(0, 0);
                            if (data->DiskDirectoryTree != NULL)
                            {
                                if (dosName != NULL)
                                    *dosName = subDirDos;
                            }
                            data->EnumTmpFileName = subDir;
                            return data->EnumTmpFileName.c_str(); // owned until next enumeration
                        }
                        // finish exiting and move forward
                        if (data->DiskDirectoryTree == NULL)
                            data->EnumLastDir = data->ArchiveDir;
                        else
                            data->EnumLastDir = data->DiskDirectoryTree;
                        data->EnumLastDir = data->EnumLastDir->GetSalamanderDir(dir, TRUE);
                        data->EnumLastIndex = data->EnumLastDir->GetIndex(subDir.c_str());

                        if (fileData != NULL) // find CFileData for the subdirectory that we are exiting
                        {
                            *fileData = data->EnumLastDir->GetDirEx(data->EnumLastIndex);
                        }

                        if (isDir != NULL)
                            *isDir = TRUE;
                        if (size != NULL)
                            *size = CQuadWord(0, 0);
                        int zipPathLen = (int)strlen(curZIPPath);
                        data->EnumTmpFileName = data->EnumLastPath.substr(zipPathLen + (zipPathLen > 0 ? 1 : 0));
                        data->EnumTmpFileName += '\\';
                        data->EnumTmpFileName += subDir;
                        if (data->DiskDirectoryTree != NULL)
                        {
                            strcpy(data->EnumTmpDosFileName, data->EnumLastDosPath); // if used, zipPathLen == 0
                            strcat(data->EnumTmpDosFileName, "\\");
                            strcat(data->EnumTmpDosFileName, subDirDos);
                            if (dosName != NULL)
                                *dosName = data->EnumTmpDosFileName;
                        }
                        return data->EnumTmpFileName.c_str(); // return the directory when exiting
                    }
                }
            }
        }
    }
    return NULL;
}

const char* _PanelSalEnumSelection(int enumFiles, const char** dosName, BOOL* isDir, CQuadWord* size,
                                   const CFileData** fileData, void* param, HWND parent, int* errorOccured)
{
    try
    {
        return PanelSalEnumSelectionImpl(enumFiles, dosName, isDir, size, fileData, param, parent, errorOccured);
    }
    catch (const std::bad_alloc&)
    {
        TRACE_E(LOW_MEMORY);
    }
    catch (...)
    {
        TRACE_E("Invalid archive selection enumeration state");
    }

    auto* data = static_cast<CPanelTmpEnumData*>(param);
    data->CurrentIndex = data->IndexesCount;
    if (errorOccured != NULL)
        *errorOccured = SALENUM_CANCEL;
    if (fileData != NULL)
        *fileData = NULL;
    if (dosName != NULL)
        *dosName = NULL;
    if (isDir != NULL)
        *isDir = FALSE;
    if (size != NULL)
        *size = CQuadWord(0, 0);
    return NULL;
}

const char* WINAPI PanelSalEnumSelection(HWND parent, int enumFiles, BOOL* isDir, CQuadWord* size,
                                         const CFileData** fileData, void* param, int* errorOccured)
{
    CALL_STACK_MESSAGE_NONE
    if (errorOccured != NULL)
        *errorOccured = SALENUM_SUCCESS;
    if (enumFiles == 3)
    {
        TRACE_E("PanelSalEnumSelection(): invalid parameter: enumFiles==3, changing to 1");
        enumFiles = 1;
    }
    return _PanelSalEnumSelection(enumFiles, NULL, isDir, size, fileData, param, parent, errorOccured);
}

BOOL CFilesWindow::UnpackUnicodeArchiveRows(const char* targetDir, const int* indexes, int count)
{
    if (!HasUnicodeArchivePanel() || !targetDir || !indexes || count <= 0)
        return FALSE;
    DWORD error = ERROR_SUCCESS;
    DWORD published = 0;
    DWORD skipped = 0;
    DWORD cleanup = ERROR_SUCCESS;
    const char* failureDetail = nullptr;
    bool hasDirectories = false;
    try
    {
        const auto* tree = GetArchiveDir()->GetWidePanelTree();
        auto* plugin = GetPluginDataForPluginIface();
        std::size_t directory = 0;
        std::wstring target;
        if (!plugin || !tree ||
            tree->ResolveProjectedDirectory(GetZIPPath(), directory) != ERROR_SUCCESS ||
            !Salamander::TryGetUnicodePanelDirectory(targetDir, target))
            error = ERROR_INVALID_DATA;
        else
        {
            std::vector<const CFileData*> rows;
            std::vector<BOOL> dirs;
            rows.reserve(count);
            dirs.reserve(count);
            CQuadWord total(0, 0);
            for (int i = 0; i < count; ++i)
            {
                const int index = indexes[i];
                if (index < 0 || index >= Dirs->Count + Files->Count)
                {
                    error = ERROR_INVALID_DATA;
                    break;
                }
                const bool isDirectory = index < Dirs->Count;
                const auto& row = isDirectory ? Dirs->At(index) : Files->At(index - Dirs->Count);
                hasDirectories |= isDirectory;
                rows.push_back(&row);
                dirs.push_back(isDirectory);
                if (!isDirectory)
                    total += row.Size;
            }
            if (error == ERROR_SUCCESS)
            {
                if (!TestFreeSpace(HWindow, targetDir, total, LoadStr(IDS_UNPACKCOPY)))
                    return FALSE;
                CSalamanderForOperations operations(this);
                operations.OpenProgressDialog(LoadStr(IDS_UNPACKCOPY), FALSE, NULL, FALSE);
                if (!operations.ProgressGetHWND())
                    error = ERROR_GEN_FAILURE;
                else
                {
                    error = plugin->TryExtractArchivePanelRowsW(&operations, *tree, directory,
                        rows.data(), dirs.data(), rows.size(), target.c_str(), published, cleanup, skipped, failureDetail);
                    operations.CloseProgressDialog();
                }
            }
        }
    }
    catch (const std::bad_alloc&)
    {
        error = ERROR_NOT_ENOUGH_MEMORY;
    }
    catch (...)
    {
        error = ERROR_INVALID_DATA;
    }
    if (error == ERROR_SUCCESS && cleanup == ERROR_SUCCESS &&
        skipped <= static_cast<DWORD>(count) && published == static_cast<DWORD>(count) - skipped)
        return TRUE;
    if (error != ERROR_CANCELLED || cleanup != ERROR_SUCCESS || published)
    {
        char message[1024];
        const DWORD diagnostic = cleanup != ERROR_SUCCESS ? cleanup :
                                 error != ERROR_SUCCESS ? error : ERROR_INVALID_DATA;
        if (hasDirectories)
            _snprintf_s(message, _TRUNCATE, "%s (0x%08lX)", GetErrorText(diagnostic), diagnostic);
        else
            _snprintf_s(message, _TRUNCATE, "%s (0x%08lX; %lu/%d)", GetErrorText(diagnostic),
                        diagnostic, published, count);
        if (failureDetail)
        {
            const size_t used = strlen(message);
            _snprintf_s(message + used, _countof(message) - used, _TRUNCATE, "\n\n%s", failureDetail);
        }
        SalMessageBox(HWindow, message, LoadStr(IDS_ERRORCOPY), MB_OK | MB_ICONEXCLAMATION);
    }
    return FALSE;
}

BOOL CFilesWindow::DeleteUnicodeArchiveRows(const int* indexes, int count)
{
    DWORD error = ERROR_INVALID_DATA;
    try
    {
        const auto* tree = GetArchiveDir()->GetWidePanelTree();
        auto* plugin = GetPluginDataForPluginIface();
        std::size_t directory = 0;
        if (tree && plugin && indexes && count > 0 &&
            tree->ResolveProjectedDirectory(GetZIPPath(), directory) == ERROR_SUCCESS)
        {
            std::vector<const CFileData*> rows;
            std::vector<BOOL> dirs;
            rows.reserve(count);
            dirs.reserve(count);
            error = ERROR_SUCCESS;
            for (int i = 0; i < count; ++i)
            {
                const int index = indexes[i];
                if (index < Dirs->Count || index >= Dirs->Count + Files->Count)
                {
                    error = ERROR_NOT_SUPPORTED;
                    break;
                }
                rows.push_back(&Files->At(index - Dirs->Count));
                dirs.push_back(FALSE);
            }
            if (error == ERROR_SUCCESS)
            {
                CSalamanderForOperations operations(this);
                operations.OpenProgressDialog(LoadStr(IDS_CONFIRM_DELETE_TITLE), FALSE, NULL, FALSE);
                if (!operations.ProgressGetHWND())
                    error = ERROR_GEN_FAILURE;
                else
                {
                    error = plugin->TryDeleteArchivePanelRowsW(&operations, *tree, directory,
                        PluginData.GetInterface(), rows.data(), dirs.data(), rows.size());
                    operations.CloseProgressDialog();
                }
            }
        }
    }
    catch (const std::bad_alloc&) { error = ERROR_NOT_ENOUGH_MEMORY; }
    catch (...) { error = ERROR_INVALID_DATA; }
    if (error != ERROR_SUCCESS && error != ERROR_CANCELLED)
        SalMessageBox(HWindow, GetErrorText(error), LoadStr(IDS_ERRORTITLE), MB_OK | MB_ICONEXCLAMATION);
    return error == ERROR_SUCCESS;
}

void CFilesWindow::UnpackZIPArchive(CFilesWindow* target, BOOL deleteOp, const char* tgtPath)
{
    CALL_STACK_MESSAGE3("CFilesWindow::UnpackZIPArchive(, %d, %s)", deleteOp, tgtPath);
    const bool wideDelete = HasUnicodeArchivePanel() && deleteOp;
    bool refreshWideDelete = false;
    if (wideDelete)
    {
        auto* plugin = GetPluginDataForPluginIface();
        const int format = PackerFormatConfig.PackIsArchive(GetZIPArchive());
        // Honor the configured edit provider. Never send a projected W
        // row name to a legacy or external archiver.
        if (!plugin || !plugin->SupportsUnicodeArchiveDeletionW() ||
            !format || !PackerFormatConfig.GetUsePacker(format - 1) ||
            PackerFormatConfig.GetPackerIndex(format - 1) >= 0 ||
            Plugins.Get(-PackerFormatConfig.GetPackerIndex(format - 1) - 1) != plugin)
        {
            SalMessageBox(HWindow, GetErrorText(ERROR_NOT_SUPPORTED), LoadStr(IDS_ERRORTITLE),
                          MB_OK | MB_ICONEXCLAMATION);
            return;
        }
    }
    if (HasUnicodeArchivePanel() && target && target->Is(ptDisk) &&
        strlen(target->GetPath()) >= MAX_PATH)
    {
        SalMessageBox(HWindow, LoadStr(IDS_TOOLONGNAME), LoadStr(IDS_ERRORCOPY), MB_OK | MB_ICONEXCLAMATION);
        return;
    }
    if (Files->Count + Dirs->Count == 0)
        return;

    // restore DefaultDir
    MainWindow->UpdateDefaultDir(MainWindow->GetActivePanel() == this);

    BeginStopRefresh(); // the snooper takes a break

    //---  obtain the files and directories to work with
    char subject[MAX_PATH + 100]; // text for the Unpack dialog (which is being unpacked)
    std::wstring wideName;
    std::wstring wideSubject;
    char path[MAX_PATH + 200];
    char expanded[200];
    CPanelTmpEnumData data;
    BOOL subDir;
    if (Dirs->Count > 0)
        subDir = (strcmp(Dirs->At(0).Name, "..") == 0);
    else
        subDir = FALSE;
    data.IndexesCount = GetSelCount();
    if (data.IndexesCount > 1) // valid selection
    {
        int files = 0; // number of selected files
        data.Indexes = new int[data.IndexesCount];
        if (data.Indexes == NULL)
        {
            TRACE_E(LOW_MEMORY);
            EndStopRefresh(); // the snooper resumes now
            return;
        }
        else
        {
            GetSelItems(data.IndexesCount, data.Indexes);
            int i = data.IndexesCount;
            while (i--)
            {
                BOOL isDir = data.Indexes[i] < Dirs->Count;
                CFileData* f = isDir ? &Dirs->At(data.Indexes[i]) : &Files->At(data.Indexes[i] - Dirs->Count);
                if (!isDir)
                    files++;
            }
        }
        // build the subject for the dialog
        ExpandPluralFilesDirs(expanded, 200, files, data.IndexesCount - files, epfdmNormal, FALSE);
    }
    else // take the selected file or directory
    {
        int index;
        if (data.IndexesCount == 0)
            index = GetCaretIndex();
        else
            GetSelItems(1, &index);

        if (subDir && index == 0)
        {
            EndStopRefresh(); // the snooper resumes now
            return;           // nothing to do
        }
        else
        {
            data.Indexes = new int[1];
            if (data.Indexes == NULL)
            {
                TRACE_E(LOW_MEMORY);
                EndStopRefresh(); // the snooper resumes now
                return;
            }
            else
            {
                data.Indexes[0] = index;
                data.IndexesCount = 1;
                // build the subject for the dialog
                BOOL isDir = index < Dirs->Count;
                CFileData* f = isDir ? &Dirs->At(index) : &Files->At(index - Dirs->Count);
                if (HasUnicodeArchivePanel())
                {
                    if (!TryGetUnicodeArchiveRowName(*f, isDir, wideName) || wideName.empty())
                    {
                        delete[] data.Indexes;
                        EndStopRefresh();
                        SalMessageBox(HWindow, GetErrorText(ERROR_INVALID_DATA), LoadStr(IDS_ERRORCOPY), MB_OK | MB_ICONEXCLAMATION);
                        return;
                    }
                    // Use the existing localized subject template, but substitute
                    // the native name only after widening its formatted text.
                    // This control character is internal and must never be shown.
                    strcpy(path, "\x01");
                }
                else
                    AlterFileName(path, f->Name, -1, Configuration.FileNameFormat, 0, index < Dirs->Count);
                lstrcpy(expanded, LoadStr(isDir ? IDS_QUESTION_DIRECTORY : IDS_QUESTION_FILE));
            }
        }
    }
    sprintf(subject, LoadStr(deleteOp ? IDS_CONFIRM_DELETEFROMARCHIVE : IDS_COPYFROMARCHIVETO), expanded);
    CTruncatedString str;
    const BOOL subjectReady = str.Set(subject, data.IndexesCount > 1 ? NULL : path);
    if (!wideName.empty())
    {
        DWORD subjectError = subjectReady ? ERROR_INVALID_DATA : ERROR_NOT_ENOUGH_MEMORY;
        try
        {
            if (subjectReady && Salamander::TryGetUnicodePanelDirectory(str.Get(), wideSubject))
            {
                const auto marker = wideSubject.find(L'\x01');
                if (marker != std::wstring::npos &&
                    wideSubject.find(L'\x01', marker + 1) == std::wstring::npos)
                {
                    wideSubject.replace(marker, 1, wideName);
                    subjectError = ERROR_SUCCESS;
                }
            }
        }
        catch (const std::bad_alloc&)
        {
            subjectError = ERROR_NOT_ENOUGH_MEMORY;
        }
        catch (...)
        {
            subjectError = ERROR_INVALID_DATA;
        }
        if (subjectError != ERROR_SUCCESS)
        {
            delete[] data.Indexes;
            EndStopRefresh();
            SalMessageBox(HWindow, GetErrorText(subjectError), LoadStr(IDS_ERRORCOPY), MB_OK | MB_ICONEXCLAMATION);
            return;
        }
    }

    if (wideDelete)
    {
        // The first W mutation contract covers exact file rows, including
        // multi-selection; directory subtree mutation needs its own
        // nonempty-directory confirmation and identity contract.
        for (int i = 0; i < data.IndexesCount; ++i)
        {
            if (data.Indexes[i] < Dirs->Count || data.Indexes[i] >= Dirs->Count + Files->Count)
            {
                delete[] data.Indexes;
                EndStopRefresh();
                SalMessageBox(HWindow, GetErrorText(ERROR_NOT_SUPPORTED), LoadStr(IDS_ERRORTITLE),
                              MB_OK | MB_ICONEXCLAMATION);
                return;
            }
        }
    }
    data.CurrentIndex = 0;
    data.ZIPPath = GetZIPPath();
    data.Dirs = Dirs;
    data.Files = Files;
    data.ArchiveDir = GetArchiveDir();
    data.EnumLastDir = NULL;
    data.EnumLastIndex = -1;

    char changesRoot[MAX_PATH]; // directory from which changes on disk are taken into account
    changesRoot[0] = 0;

    if (!deleteOp) // copy
    {
        //---  obtain the target directory
        if (target != NULL && target->Is(ptDisk))
        {
            strcpy(path, target->GetPath());

            target->UserWorkedOnThisPath = TRUE; // default action = operate with the path in the target panel
        }
        else
            path[0] = 0;

        CCopyMoveDialog dlg(HWindow, path, MAX_PATH, LoadStr(IDS_UNPACKCOPY), &str, IDD_COPYDIALOG,
                            Configuration.CopyHistory, COPY_HISTORY_SIZE, TRUE,
                            wideSubject.empty() ? nullptr : &wideSubject);

    _DLG_AGAIN:

        if (tgtPath != NULL || dlg.Execute() == IDOK)
        {
            if (tgtPath != NULL)
                lstrcpyn(path, tgtPath, MAX_PATH);
            UpdateWindow(MainWindow->HWindow);
            //---  for disk paths, convert '/' to '\\' and remove duplicate '\\'
            if (!IsPluginFSPath(path) &&
                (path[0] != 0 && path[1] == ':' ||                                             // paths like X:...
                 (path[0] == '/' || path[0] == '\\') && (path[1] == '/' || path[1] == '\\') || // UNC paths
                 Is(ptDisk) || Is(ptZIPArchive)))                                              // disk+archive relative paths
            {                                                                                  // this is a disk path (absolute or relative) - convert all '/' to '\\' and remove duplicate '\\'
                SlashesToBackslashesAndRemoveDups(path);
            }
            //---  adjust the entered path -> convert to absolute, without '.' and '..'

            int len = (int)strlen(path);
            BOOL backslashAtEnd = (len > 0 && path[len - 1] == '\\'); // path ends with a backslash -> must be a directory
            BOOL mustBePath = (len == 2 && LowerCase[path[0]] >= 'a' && LowerCase[path[0]] <= 'z' &&
                               path[1] == ':'); // a path like "c:" must remain a directory after expansion (not a file)

            int pathType;
            BOOL pathIsDir;
            char* secondPart;
            char textBuf[2 * MAX_PATH + 200];
            if (ParsePath(path, pathType, pathIsDir, secondPart, LoadStr(IDS_ERRORCOPY), NULL, NULL, MAX_PATH))
            {
                // instead of a 'switch', use 'if' so that 'break' and 'continue' work correctly
                if (pathType == PATH_TYPE_WINDOWS) // Windows path (disk + UNC)
                {
                    char newDirs[MAX_PATH]; // if a directory is being created for the operation, remember its name (so we can delete it in case of an error)
                    newDirs[0] = 0;

                    if (pathIsDir) // the existing part of the path is a directory
                    {
                        if (*secondPart != 0) // the path contains a segment that does not exist
                        {
                            if (!backslashAtEnd && !mustBePath) // the new path must end with a backslash; otherwise it is an operation mask (unsupported)
                            {
                                SalMessageBox(HWindow, LoadStr(IDS_UNPACK_OPMASKSNOTSUP), LoadStr(IDS_ERRORCOPY),
                                              MB_OK | MB_ICONEXCLAMATION);
                                if (tgtPath != NULL)
                                {
                                    UpdateWindow(MainWindow->HWindow);
                                    delete[] (data.Indexes);
                                    EndStopRefresh();
                                    return;
                                }
                                goto _DLG_AGAIN;
                            }

                            // create the new directories
                            strcpy(newDirs, path);

                            if (Configuration.CnfrmCreatePath) // ask whether the path should be created
                            {
                                BOOL dontShow = FALSE;
                                sprintf(textBuf, LoadStr(IDS_MOVECOPY_CREATEPATH), newDirs);

                                MSGBOXEX_PARAMS params;
                                memset(&params, 0, sizeof(params));
                                params.HParent = HWindow;
                                params.Flags = MSGBOXEX_YESNO | MSGBOXEX_ICONQUESTION | MSGBOXEX_SILENT | MSGBOXEX_ESCAPEENABLED | MSGBOXEX_HINT;
                                params.Caption = LoadStr(IDS_UNPACKCOPY);
                                params.Text = textBuf;
                                params.CheckBoxText = LoadStr(IDS_MOVECOPY_CREATEPATH_CNFRM);
                                params.CheckBoxValue = &dontShow;
                                BOOL cont = (SalMessageBoxEx(&params) != IDYES);
                                Configuration.CnfrmCreatePath = !dontShow;
                                if (cont)
                                {
                                    SalPathAddBackslash(path, MAX_PATH + 200);
                                    if (tgtPath != NULL)
                                    {
                                        UpdateWindow(MainWindow->HWindow);
                                        delete[] (data.Indexes);
                                        EndStopRefresh();
                                        return;
                                    }
                                    goto _DLG_AGAIN;
                                }
                            }

                            BOOL ok = TRUE;
                            char* st = newDirs + (secondPart - path);
                            char* firstSlash = NULL;
                            while (1)
                            {
                                BOOL invalidPath = *st != 0 && *st <= ' ';
                                char* slash = strchr(st, '\\');
                                if (slash != NULL)
                                {
                                    if (slash > st && (*(slash - 1) <= ' ' || *(slash - 1) == '.'))
                                        invalidPath = TRUE;
                                    *slash = 0;
                                    if (firstSlash == NULL)
                                        firstSlash = slash;
                                }
                                else
                                {
                                    if (*st != 0)
                                    {
                                        char* end = st + strlen(st) - 1;
                                        if (*end <= ' ' || *end == '.')
                                            invalidPath = TRUE;
                                    }
                                }
                                if (invalidPath || !CreateDirectory(newDirs, NULL))
                                {
                                    sprintf(textBuf, LoadStr(IDS_CREATEDIRFAILED), newDirs);
                                    SalMessageBox(HWindow, textBuf, LoadStr(IDS_ERRORCOPY), MB_OK | MB_ICONEXCLAMATION);
                                    ok = FALSE;
                                    break;
                                }
                                if (slash != NULL)
                                    *slash = '\\';
                                else
                                    break; // that was the last '\\'
                                st = slash + 1;
                            }

                            // determine the original path (from which new directories were created)
                            memcpy(changesRoot, path, secondPart - path);
                            changesRoot[secondPart - path] = 0;

                            if (!ok)
                            {
                                //--- refresh directories that are not refreshed automatically
                                // if directory creation failed, report the changes immediately (the user may
                                // choose a completely different path next time); the newly created path is not removed (almost dead code)
                                MainWindow->PostChangeOnPathNotification(changesRoot, TRUE);

                                SalPathAddBackslash(path, MAX_PATH + 200);
                                if (tgtPath != NULL)
                                {
                                    UpdateWindow(MainWindow->HWindow);
                                    delete[] (data.Indexes);
                                    EndStopRefresh();
                                    return;
                                }
                                goto _DLG_AGAIN;
                            }
                            if (firstSlash != NULL)
                                *firstSlash = 0; // put the name of the first created directory into newDirs
                        }
                    }
                    else // overwrite file - 'secondPart' points to the filename in 'path'
                    {
                        SalMessageBox(HWindow, LoadStr(IDS_UNPACK_OPMASKSNOTSUP), LoadStr(IDS_ERRORCOPY),
                                      MB_OK | MB_ICONEXCLAMATION);
                        if (backslashAtEnd || mustBePath)
                            SalPathAddBackslash(path, MAX_PATH + 200);
                        if (tgtPath != NULL)
                        {
                            UpdateWindow(MainWindow->HWindow);
                            delete[] (data.Indexes);
                            EndStopRefresh();
                            return;
                        }
                        goto _DLG_AGAIN;
                    }

                    // if no new directories are created, changes start at the target path
                    if (changesRoot[0] == 0)
                        strcpy(changesRoot, path);

                    //---  actual unpacking
                    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
                    const BOOL unpacked = HasUnicodeArchivePanel()
                        ? UnpackUnicodeArchiveRows(path, data.Indexes, data.IndexesCount)
                        : PackUncompress(MainWindow->HWindow, this, GetZIPArchive(), PluginData.GetInterface(),
                                         path, GetZIPPath(), PanelSalEnumSelection, &data);
                    if (unpacked)
                    {                        // unpacking succeeded
                        if (tgtPath == NULL) // Only if this is not drag&drop; selection is not cleared there.
                        {
                            SetSel(FALSE, -1, TRUE);                        // explicit redraw
                            PostMessage(HWindow, WM_USER_SELCHANGED, 0, 0); // sel-change notify
                        }
                    }
                    else
                    {
                        if (newDirs[0] != 0)
                            RemoveEmptyDirs(newDirs);
                    }
                    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);

                    if (GetForegroundWindow() == MainWindow->HWindow) // for unknown reasons, focus disappears from the panel during drag and drop to Explorer; restore it to the panel
                        RestoreFocusInSourcePanel();
                }
                else
                {
                    SalMessageBox(HWindow, LoadStr(IDS_UNPACK_ONLYDISK), LoadStr(IDS_ERRORCOPY),
                                  MB_OK | MB_ICONEXCLAMATION);
                    if (pathType == PATH_TYPE_ARCHIVE && (backslashAtEnd || mustBePath))
                    {
                        SalPathAddBackslash(path, MAX_PATH + 200);
                    }
                    if (tgtPath != NULL)
                    {
                        UpdateWindow(MainWindow->HWindow);
                        delete[] (data.Indexes);
                        EndStopRefresh();
                        return;
                    }
                    goto _DLG_AGAIN;
                }
            }
            else
            {
                if (tgtPath != NULL)
                {
                    UpdateWindow(MainWindow->HWindow);
                    delete[] (data.Indexes);
                    EndStopRefresh();
                    return;
                }
                goto _DLG_AGAIN;
            }

            //---  refresh directories that are not automatically refreshed
            // changes on the target path and its subdirectories (creating new directories and unpacking
            // files/directories)
            MainWindow->PostChangeOnPathNotification(changesRoot, TRUE);
            // change in the directory containing the archive (should not occur during unpack, but refresh just in case it does)
            MainWindow->PostChangeOnPathNotification(GetPath(), FALSE);
        }
    }
    else // Delete icon
    {
        //---  ask whether the user is sure they want to delete
        HICON hIcon = (HICON)HANDLES(LoadImage(Shell32DLL, MAKEINTRESOURCE(WindowsVistaAndLater ? 16777 : 161), // delete icon
                                               IMAGE_ICON, 32, 32, IconLRFlags));
        if (!Configuration.CnfrmFileDirDel ||
            CMessageBox(HWindow, MSGBOXEX_YESNO | MSGBOXEX_ESCAPEENABLED | MSGBOXEX_SILENT,
                        LoadStr(IDS_CONFIRM_DELETE_TITLE), &str, NULL,
                        NULL, hIcon, 0, NULL, NULL, NULL, NULL,
                        wideSubject.empty() ? nullptr : &wideSubject)
                    .Execute() == IDYES)
        {
            UpdateWindow(MainWindow->HWindow);
            //---  finding non-empty directories - ask about deleting them if needed
            BOOL cancel = FALSE;
            if (Configuration.CnfrmNEDirDel)
            {
                int i;
                for (i = 0; i < data.IndexesCount; i++)
                {
                    if (data.Indexes[i] < Dirs->Count)
                    {
                        int dirsCount = 0;
                        int filesCount = 0;
                        GetArchiveDir()->GetDirSize(GetZIPPath(), Dirs->At(data.Indexes[i]).Name,
                                                    &dirsCount, &filesCount);
                        if (dirsCount + filesCount > 0)
                        {
                            int res = IDCANCEL;
                            try
                            {
                                std::string name = GetArchiveDisplayPath();
                                name += '\\';
                                name += Dirs->At(data.Indexes[i]).Name;
                                const char* format = LoadStr(IDS_NONEMPTYDIRDELCONFIRM);
                                const int length = _scprintf(format, name.c_str());
                                if (length >= 0)
                                {
                                    std::vector<char> text(static_cast<size_t>(length) + 1);
                                    if (sprintf_s(text.data(), text.size(), format, name.c_str()) == length)
                                        res = SalMessageBox(HWindow, text.data(), LoadStr(IDS_QUESTION),
                                                            MB_YESNOCANCEL | MB_ICONQUESTION);
                                }
                            }
                            catch (...)
                            {
                                // Never delete after a failed confirmation preparation.
                                TRACE_E("Unable to prepare archive directory deletion confirmation.");
                            }
                            if (res == IDCANCEL)
                            {
                                cancel = TRUE;
                                break;
                            }
                            if (res == IDNO)
                            {
                                memmove(data.Indexes + i, data.Indexes + i + 1, (data.IndexesCount - i - 1) * sizeof(int));
                                data.IndexesCount--;
                                i--;
                            }
                        }
                    }
                }
                if (data.IndexesCount == 0)
                    cancel = TRUE;
            }
            //---  actual deletion
            if (!cancel)
            {
                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
                if (wideDelete ? DeleteUnicodeArchiveRows(data.Indexes, data.IndexesCount)
                               : PackDelFromArc(MainWindow->HWindow, this, GetZIPArchive(), PluginData.GetInterface(),
                                                GetZIPPath(), PanelSalEnumSelection, &data))
                {                                                   // deletion succeeded
                    refreshWideDelete = wideDelete;
                    SetSel(FALSE, -1, TRUE);                        // explicit redraw
                    PostMessage(HWindow, WM_USER_SELCHANGED, 0, 0); // sel-change notify
                }
                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);

                //---  refresh directories that are not automatically refreshed
                // change in the directory containing the archive
                MainWindow->PostChangeOnPathNotification(GetPath(), FALSE);
            }
        }
        HANDLES(DestroyIcon(hIcon));
    }

    UpdateWindow(MainWindow->HWindow);
    delete[] (data.Indexes);

    if (refreshWideDelete)
    {
        // The committed W mutation invalidates the displayed snapshot.
        // Do not wait for the snooper or an asynchronous path notification
        // before returning to the panel. Force a new listing even if the
        // replacement archive happens to have the same size and timestamp.
        // No selection indices or borrowed plugin rows are in use now.
        SetZIPArchiveSize(CQuadWord(-1, -1));
        RefreshDirectory();
    }

    //---  if any Salamander window is active, suspend mode ends
    EndStopRefresh();
}

void CFilesWindow::DeleteFromZIPArchive()
{
    CALL_STACK_MESSAGE1("CFilesWindow::DeleteFromZIPArchive()");
    UnpackZIPArchive(NULL, TRUE); // almost the same operation
}

BOOL _ReadDirectoryTree(HWND parent, char (&path)[MAX_PATH], char* name, CSalamanderDirectory* dir,
                        int* errorOccured, BOOL getLinkTgtFileSize, BOOL* errGetFileSizeOfLnkTgtIgnAll,
                        int* containsDirLinks, char* linkName)
{
    CALL_STACK_MESSAGE4("_ReadDirectoryTree(, %s, %s, , , %d, , ,)", path, name, getLinkTgtFileSize);
    char* end = path + strlen(path);
    char text[2 * MAX_PATH + 100];
    if ((end - path) + (*(end - 1) != '\\' ? 1 : 0) + strlen(name) + 2 >= _countof(path))
        return TRUE; // path too long: continue; report the error during enumeration
    if (*(end - 1) != '\\')
    {
        *end++ = '\\';
        *end = 0;
    }
    strcpy(end, name);
    strcat(end, "\\*");

    WIN32_FIND_DATA file;
    HANDLE find = HANDLES_Q(FindFirstFile(path, &file));
    *end = 0; // restore the path
    if (find == INVALID_HANDLE_VALUE)
    {
        DWORD err = GetLastError();
        if (err != ERROR_FILE_NOT_FOUND && err != ERROR_NO_MORE_FILES)
        {
            if (errorOccured != NULL)
                *errorOccured = SALENUM_ERROR;
            strcpy(end, name);
            sprintf(text, LoadStr(IDS_CANNOTREADDIR), path, GetErrorText(err));
            *end = 0; // restore the path
            if (parent != NULL &&
                SalMessageBox(parent, text, LoadStr(IDS_ERRORTITLE),
                              MB_OKCANCEL | MB_ICONEXCLAMATION) == IDCANCEL)
            {
                if (errorOccured != NULL)
                    *errorOccured = SALENUM_CANCEL;
                return FALSE; // user wants to cancel
            }
        }
        return TRUE; // user wants to continue
    }
    else
    {
        strcpy(end, name);
        char* end2 = end + strlen(end);
        BOOL ok = TRUE;
        CFileData newF; // we no longer work with these items
        if (dir != NULL)
        {
            newF.PluginData = -1; // -1 is arbitrary, ignored
            newF.Association = 0;
            newF.Selected = 0;
            newF.Shared = 0;
            newF.Archive = 0;
            newF.SizeValid = 0;
            newF.Dirty = 0; // unnecessary, just to keep structure consistent
            newF.CutToClip = 0;
            newF.IconOverlayIndex = ICONOVERLAYINDEX_NOTUSED;
            newF.IconOverlayDone = 0;
        }
        else
            memset(&newF, 0, sizeof(newF));
        BOOL testFindNextErr = TRUE;

        do
        {
            if (file.cFileName[0] == 0 ||
                file.cFileName[0] == '.' &&
                    (file.cFileName[1] == 0 || (file.cFileName[1] == '.' && file.cFileName[2] == 0)))
                continue; // "." and ".."

            static DWORD lastBreakCheck = 0;
            if (containsDirLinks != NULL && GetTickCount() - lastBreakCheck > 200)
            {
                lastBreakCheck = GetTickCount();
                if (UserWantsToCancelSafeWaitWindow())
                {
                    *containsDirLinks = 2; // after interruption simulate an error to ensure the search immediately ends
                    ok = FALSE;
                    testFindNextErr = FALSE;
                    break;
                }
            }

            if (dir != NULL)
            {
                newF.Size = CQuadWord(file.nFileSizeLow, file.nFileSizeHigh);

                BOOL cancel = FALSE;
                if (getLinkTgtFileSize &&
                    (file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 &&   // it's a file
                    (file.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0) // it's a link
                {                                                                // for a symlink determine the target file size
                    CQuadWord size;
                    if (SalPathAppend(path, file.cFileName, _countof(path)))
                    { // only if the path is not too long (any resulting error will be reported during enumeration)
                        if (GetLinkTgtFileSize(parent, path, NULL, &size, &cancel, errGetFileSizeOfLnkTgtIgnAll))
                            newF.Size = size;
                        else
                        {
                            if (cancel && errorOccured != NULL)
                                *errorOccured = SALENUM_CANCEL;
                        }
                    }
                    *end2 = 0; // restore 'path' to its original state
                }

                newF.Name = !cancel ? DupStr(file.cFileName) : NULL;
                newF.DosName = NULL;
                if (cancel || newF.Name == NULL)
                {
                    ok = FALSE;
                    testFindNextErr = FALSE;
                    break;
                }
                newF.NameLen = strlen(newF.Name);
                if (!Configuration.SortDirsByExt && (file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) // directory, so it is certainly a disk
                {
                    newF.Ext = newF.Name + newF.NameLen; // directories have no extensions
                }
                else
                {
                    newF.Ext = strrchr(newF.Name, '.');
                    if (newF.Ext == NULL)
                        newF.Ext = newF.Name + newF.NameLen; // ".cvspass" is treated as an extension in Windows ...
                                                             //        if (newF.Ext == NULL || newF.Ext == newF.Name) newF.Ext = newF.Name + newF.NameLen;
                    else
                        newF.Ext++;
                }

                if (file.cAlternateFileName[0] != 0)
                {
                    newF.DosName = DupStr(file.cAlternateFileName);
                    if (newF.DosName == NULL)
                    {
                        free(newF.Name);
                        ok = FALSE;
                        testFindNextErr = FALSE;
                        break;
                    }
                }

                newF.Attr = file.dwFileAttributes;
                newF.LastWrite = file.ftLastWriteTime;
                newF.Hidden = newF.Attr & FILE_ATTRIBUTE_HIDDEN ? 1 : 0;
                newF.IsOffline = newF.Attr & FILE_ATTRIBUTE_OFFLINE ? 1 : 0;
            }

            if (file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) // directory, so it is definitely on disk
            {
                CSalamanderDirectory* salDir = NULL;
                if (dir != NULL)
                {
                    newF.IsLink = (newF.Attr & FILE_ATTRIBUTE_REPARSE_POINT) ? 1 : 0; // volume mount point or junction point = show the directory with a link overlay
                    BOOL addDirOK = dir->AddDir("", newF, NULL);
                    if (addDirOK)
                        salDir = dir->GetSalamanderDir(newF.Name, FALSE); // allocate a sal-dir for the record
                    else
                    {
                        free(newF.Name);
                        if (newF.DosName != NULL)
                            free(newF.DosName);
                    }
                    if (salDir == NULL)
                    {
                        ok = FALSE;
                        testFindNextErr = FALSE;
                        break;
                    }
                }
                else // we are only looking for the first directory link
                {
                    if ((file.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
                    {
                        *containsDirLinks = 1; // after finding one simulate an error to end the search immediately
                        *end2 = 0;
                        _snprintf_s(linkName, MAX_PATH, _TRUNCATE, "%s\\%s", path, file.cFileName); // truncation is fine, it is only for the message text
                        ok = FALSE;
                        testFindNextErr = FALSE;
                        break;
                    }
                }
                if (!_ReadDirectoryTree(parent, path, file.cFileName, salDir, errorOccured, getLinkTgtFileSize,
                                        errGetFileSizeOfLnkTgtIgnAll, containsDirLinks, linkName))
                {
                    ok = FALSE;
                    testFindNextErr = FALSE;
                    break;
                }
            }
            else // file
            {
                if (dir != NULL)
                {
                    if (newF.Attr & FILE_ATTRIBUTE_REPARSE_POINT)
                        newF.IsLink = 1; // if the file is a reparse point (maybe impossible) display it with a link overlay
                    else
                        newF.IsLink = IsFileLink(newF.Ext);

                    if (!dir->AddFile("", newF, NULL))
                    {
                        free(newF.Name);
                        if (newF.DosName != NULL)
                            free(newF.DosName);
                        ok = FALSE;
                        testFindNextErr = FALSE;
                        break;
                    }
                }
            }
        } while (FindNextFile(find, &file));
        DWORD err = GetLastError();
        HANDLES(FindClose(find));
        *end = 0; // restore the path

        if (testFindNextErr && err != ERROR_NO_MORE_FILES)
        {
            if (errorOccured != NULL)
                *errorOccured = SALENUM_ERROR;
            strcpy(end, name);
            sprintf(text, LoadStr(IDS_CANNOTREADDIR), path, GetErrorText(err));
            *end = 0; // restore the path
            if (parent != NULL &&
                SalMessageBox(parent, text, LoadStr(IDS_ERRORTITLE),
                              MB_OKCANCEL | MB_ICONEXCLAMATION) == IDCANCEL)
            {
                if (errorOccured != NULL)
                    *errorOccured = SALENUM_CANCEL;
                return FALSE; // user canceled
            }
        }

        if (!ok)
        {
            if (errorOccured != NULL && *errorOccured == SALENUM_SUCCESS)
                *errorOccured = SALENUM_ERROR;
            return FALSE;
        }
    }
    return TRUE;
}

CSalamanderDirectory* ReadDirectoryTree(HWND parent, CPanelTmpEnumData* data, int* errorOccured,
                                        BOOL getLinkTgtFileSize, int* containsDirLinks, char* linkName)
{
    CALL_STACK_MESSAGE2("ReadDirectoryTree(, , , %d, ,)", getLinkTgtFileSize);
    if (errorOccured != NULL)
        *errorOccured = SALENUM_SUCCESS;
    if (containsDirLinks != NULL)
        *containsDirLinks = 0;
    BOOL cancel = FALSE;
    if (data->CurrentIndex >= data->IndexesCount || data->WorkPath[0] == 0)
    {
        TRACE_E("Unexpected situation in ReadDirectoryTree().");
        if (errorOccured != NULL)
            *errorOccured = SALENUM_ERROR;
        return NULL; // nothing to do
    }

    BOOL errGetFileSizeOfLnkTgtIgnAll = parent == NULL; // silent mode = do not show an error, return success

    CSalamanderDirectory* dir = containsDirLinks == NULL ? new CSalamanderDirectory(TRUE) : NULL;
    if (dir == NULL && containsDirLinks == NULL)
    {
        if (errorOccured != NULL)
            *errorOccured = SALENUM_ERROR;
        return NULL; // out of memory
    }

    int index = data->CurrentIndex;
    CFileData newF;
    if (dir != NULL)
    {
        newF.PluginData = -1; // -1 is arbitrary, ignored
        newF.Association = 0;
        newF.Selected = 0;
        newF.Shared = 0;
        newF.Archive = 0;
        newF.SizeValid = 0;
        newF.Dirty = 0; // unnecessary, just to keep structure consistent
        newF.CutToClip = 0;
        newF.IconOverlayIndex = ICONOVERLAYINDEX_NOTUSED;
        newF.IconOverlayDone = 0;
    }
    else
        memset(&newF, 0, sizeof(newF));
    while (index < data->IndexesCount)
    {
        int i = data->Indexes[index++];
        BOOL isDir = i < data->Dirs->Count;
        CFileData* f = &(isDir ? data->Dirs->At(i) : data->Files->At(i - data->Dirs->Count));
        // skip ".." as a precaution (there was a bug report in "1.6 beta 5" about this; unclear how it could occur here)
        if (f->Name[0] == '.' && f->Name[1] == '.' && f->Name[2] == 0)
            continue;

        if (dir != NULL)
        {
            newF.Name = DupStr(f->Name);
            newF.DosName = NULL;
            if (newF.Name == NULL)
                goto RETURN_ERROR;
            if (f->DosName != NULL)
            {
                newF.DosName = DupStr(f->DosName);
                if (newF.DosName == NULL)
                    goto RETURN_ERROR;
            }
            newF.NameLen = f->NameLen;
            newF.Ext = newF.Name + (f->Ext - f->Name);
            newF.Size = f->Size;
            newF.Attr = f->Attr;
            newF.LastWrite = f->LastWrite;
            newF.Hidden = f->Hidden;
            newF.IsLink = f->IsLink;
            newF.IsOffline = f->IsOffline;
        }

        char path[MAX_PATH];
        if (isDir) // directory
        {
            CSalamanderDirectory* salDir = NULL;
            if (dir != NULL)
            {
                BOOL addDirOK = dir->AddDir("", newF, NULL);
                if (addDirOK)
                {
                    newF.Name = NULL; // already in dir, must not call free() on it - in case of an error below
                    newF.DosName = NULL;
                    salDir = dir->GetSalamanderDir(f->Name, FALSE); // allocate a sal-dir for the record
                }
                if (salDir == NULL)
                    goto RETURN_ERROR;
            }
            else
            {
                if ((f->Attr & FILE_ATTRIBUTE_REPARSE_POINT) != 0) // found a directory link, stop
                {
                    *containsDirLinks = 1;
                    strcpy(path, data->WorkPath);
                    SalPathRemoveBackslash(path);
                    _snprintf_s(linkName, MAX_PATH, _TRUNCATE, "%s\\%s", path, f->Name); // truncation is fine, it is only for the message text
                    break;
                }
            }

            strcpy(path, data->WorkPath);
            if (!_ReadDirectoryTree(parent, path, f->Name, salDir, errorOccured, getLinkTgtFileSize,
                                    &errGetFileSizeOfLnkTgtIgnAll, containsDirLinks, linkName))
            {
                goto RETURN_ERROR;
            }
        }
        else // file
        {
            if (dir != NULL)
            {
                if (getLinkTgtFileSize && (newF.Attr & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
                { // for a symlink determine the target file size
                    CQuadWord size;
                    strcpy(path, data->WorkPath);
                    if (SalPathAppend(path, newF.Name, _countof(path)))
                    { // only if the path is not too long (any resulting error will be reported during enumeration)
                        if (GetLinkTgtFileSize(parent, path, NULL, &size, &cancel, &errGetFileSizeOfLnkTgtIgnAll))
                            newF.Size = size;
                        else
                        {
                            if (cancel && errorOccured != NULL)
                                *errorOccured = SALENUM_CANCEL;
                        }
                    }
                }
                if (cancel || !dir->AddFile("", newF, NULL))
                {
                RETURN_ERROR:

                    if (errorOccured != NULL && *errorOccured == SALENUM_SUCCESS)
                        *errorOccured = SALENUM_ERROR;
                    if (newF.Name != NULL)
                        free(newF.Name);
                    if (newF.DosName != NULL)
                        free(newF.DosName);
                    if (dir != NULL)
                        delete dir;
                    return NULL;
                }
            }
        }
    }
    return dir;
}

const char* WINAPI PanelEnumDiskSelection(HWND parent, int enumFiles, const char** dosName, BOOL* isDir,
                                          CQuadWord* size, DWORD* attr, FILETIME* lastWrite, void* param,
                                          int* errorOccured)
{
    CALL_STACK_MESSAGE_NONE
    CPanelTmpEnumData* data = (CPanelTmpEnumData*)param;
    if (errorOccured != NULL)
        *errorOccured = SALENUM_SUCCESS;

    if (enumFiles == -1)
    {
        if (dosName != NULL)
            *dosName = NULL;
        if (isDir != NULL)
            *isDir = FALSE;
        if (size != NULL)
            *size = CQuadWord(0, 0);
        if (attr != NULL)
            *attr = 0;
        if (lastWrite != NULL)
            memset(lastWrite, 0, sizeof(FILETIME));
        data->Reset();
        return NULL;
    }

    if (enumFiles > 0)
    {
        if (data->DiskDirectoryTree == NULL)
        {
            data->DiskDirectoryTree = ReadDirectoryTree(parent, data, errorOccured, enumFiles == 3, NULL, NULL);
            if (data->DiskDirectoryTree == NULL)
                return NULL; // error, abort
        }
        const CFileData* f = NULL;
        const char* ret = _PanelSalEnumSelection(enumFiles, dosName, isDir, size, &f, data, parent, errorOccured);
        if (ret != NULL)
        {
            if (f != NULL)
            {
                if (attr != NULL)
                    *attr = f->Attr;
                if (lastWrite != NULL)
                    *lastWrite = f->LastWrite;
            }
            else
            {
                if (attr != NULL)
                    *attr = 0;
                if (lastWrite != NULL)
                    memset(lastWrite, 0, sizeof(FILETIME));
            }
        }
        return ret;
    }
    else
    {
        if (data->CurrentIndex >= data->IndexesCount)
            return NULL;
        int i = data->Indexes[data->CurrentIndex++];
        if (isDir != NULL)
            *isDir = i < data->Dirs->Count;
        CFileData* f = &(i < data->Dirs->Count ? data->Dirs->At(i) : data->Files->At(i - data->Dirs->Count));
        if (dosName != NULL)
            *dosName = (f->DosName == NULL) ? f->Name : f->DosName;
        if (size != NULL)
            *size = f->Size;
        if (attr != NULL)
            *attr = f->Attr;
        if (lastWrite != NULL)
            *lastWrite = f->LastWrite;
        return f->Name;
    }
}

// The original disk-panel row allocation supplies the exact W leaf.
// Keep the original file open through both modal dialogs and publication;
// do not feed a compatibility alias to PanelEnumDiskSelection.
void CFilesWindow::PackUnicodeFile(CFilesWindow* target, int pluginIndex, int delFilesAfterPacking)
{
    BeginStopRefresh();
    DWORD error = ERROR_INVALID_DATA;
    std::wstring published;
    try
    {
        error = [&]() -> DWORD {
            if (delFilesAfterPacking == 1 || GetSelCount() > 1)
                return ERROR_NOT_SUPPORTED;
            const int selectedCount = GetSelCount();
            int index = GetCaretIndex();
            if (selectedCount == 1 && GetSelItems(1, &index) != 1)
                return ERROR_INVALID_DATA;
            if (index < Dirs->Count || index >= Dirs->Count + Files->Count)
                return ERROR_NOT_SUPPORTED;
            const CFileData& row = Files->At(index - Dirs->Count);
            if (row.Attr & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))
                return ERROR_NOT_SUPPORTED;
            std::wstring member;
            if (!UnicodeDiskNames.TryGetRow(row.Name, member))
                return ERROR_INVALID_DATA;

            const std::wstring directory = GetDiskPathW();
            Salamander::Utf16PathError validation;
            Salamander::Utf16DiskPath parent, source;
            Salamander::Utf16FileName leaf;
            if (!Salamander::Utf16DiskPath::TryCreateAbsolute(
                    std::u16string(directory.begin(), directory.end()), parent, validation) ||
                !Salamander::Utf16FileName::TryCreate(
                    std::u16string(member.begin(), member.end()), leaf, validation) ||
                !parent.TryAppend(leaf, source, validation))
                return ERROR_INVALID_NAME;
            const std::wstring sourcePath(source.Value().begin(), source.Value().end());
            std::wstring extended;
            DWORD result = ERROR_SUCCESS;
            if (!Salamander::TryMakeExtendedLengthPath(sourcePath.c_str(), extended, result))
                return result;

            Salamander::ArchiveMutationParentPins sourceParents;
            result = sourceParents.Open(extended);
            if (result != ERROR_SUCCESS)
                return result;
            // Do not reopen a different case spelling or a DOS alias.
            WIN32_FIND_DATAW found{};
            HANDLE find = FindFirstFileW(extended.c_str(), &found);
            if (find == INVALID_HANDLE_VALUE)
                return GetLastError();
            FindClose(find);
            if (member != found.cFileName ||
                (found.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)))
                return ERROR_INVALID_DATA;

            struct SourceHandle
            {
                HANDLE Value;
                ~SourceHandle() { if (Value != INVALID_HANDLE_VALUE) CloseHandle(Value); }
            } input{CreateFileW(extended.c_str(), GENERIC_READ, FILE_SHARE_READ,
                nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_SEQUENTIAL_SCAN, nullptr)};
            if (input.Value == INVALID_HANDLE_VALUE)
                return GetLastError();
            BY_HANDLE_FILE_INFORMATION info{};
            if (!GetFileInformationByHandle(input.Value, &info))
                return GetLastError();
            if (GetFileType(input.Value) != FILE_TYPE_DISK ||
                (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
                ((static_cast<ULONGLONG>(info.nFileSizeHigh) << 32) | info.nFileSizeLow) != row.Size.Value ||
                CompareFileTime(&info.ftLastWriteTime, &row.LastWrite) != 0)
                return ERROR_INVALID_DATA;

            if (pluginIndex != -1)
            {
                int i = 0;
                for (; i < PackerConfig.GetPackersCount(); ++i)
                    if (PackerConfig.GetPackerType(i) == -pluginIndex - 1)
                    {
                        PackerConfig.SetPreferedPacker(i);
                        break;
                    }
                if (i == PackerConfig.GetPackersCount())
                    return ERROR_NOT_SUPPORTED;
            }
            if (PackerConfig.GetPreferedPacker() == -1)
                PackerConfig.SetPreferedPacker(0);
            const int preferred = PackerConfig.GetPreferedPacker();
            if (preferred < 0 || preferred >= PackerConfig.GetPackersCount())
                return ERROR_NOT_SUPPORTED;
            std::wstring extension;
            if (!Salamander::TryGetUnicodePanelDirectory(PackerConfig.GetPackerExt(preferred), extension))
                return ERROR_INVALID_NAME;

            // Preserve the existing localized Pack subject template.
            char subject[MAX_PATH + 100];
            sprintf(subject, LoadStr(IDS_PACKTOARCHIVE), LoadStr(IDS_QUESTION_FILE));
            CTruncatedString text;
            std::wstring wideSubject;
            if (!text.Set(subject, "\x01") ||
                !Salamander::TryGetUnicodePanelDirectory(text.Get(), wideSubject))
                return ERROR_INVALID_DATA;
            const auto marker = wideSubject.find(L'\x01');
            if (marker == std::wstring::npos || wideSubject.find(L'\x01', marker + 1) != std::wstring::npos)
                return ERROR_INVALID_DATA;
            wideSubject.replace(marker, 1, member);

            std::wstring suggestion = member;
            if (selectedCount == 0)
            {
                const auto dot = suggestion.find_last_of(L'.');
                if (dot != std::wstring::npos)
                    suggestion.resize(dot);
            }
            else
            {
                suggestion = directory;
                while (!suggestion.empty() && suggestion.back() == L'\\')
                    suggestion.pop_back();
                const auto slash = suggestion.find_last_of(L'\\');
                if (slash != std::wstring::npos)
                    suggestion.erase(0, slash + 1);
            }
            if (suggestion.empty() || suggestion.find(L':') != std::wstring::npos)
                if (!Salamander::TryGetUnicodePanelDirectory(LoadStr(IDS_NEW_ARCHIVE), suggestion))
                    return ERROR_INVALID_NAME;
            // IDS_NEW_ARCHIVE may already include the trailing dot.
            if (suggestion.back() != L'.')
                suggestion += L'.';
            suggestion += extension;
            std::wstring path = suggestion, alternate = suggestion;
            if (target && target->Is(ptDisk))
            {
                std::wstring other = target->GetDiskPathW();
                if (!other.empty() && other.back() != L'\\')
                    other += L'\\';
                other += suggestion;
                if (Configuration.UseAnotherPanelForPack)
                    path = other;
                else
                    alternate = other;
            }
            PackerConfig.Move = FALSE; // W pack is copy-only
            bool firstPackDialog = true;
        chooseArchive:
            CPackDialog dlg(HWindow, path, alternate, wideSubject, &PackerConfig);
            if (firstPackDialog && !Configuration.QuickRenameSelectAll)
            {
                const auto dot = path.find_last_of(L'.');
                if (dot != std::wstring::npos)
                    dlg.SetSelectionEnd(static_cast<int>(dot));
            }
            firstPackDialog = false;
            if (dlg.Execute() != IDOK)
                return ERROR_CANCELLED;

            const int chosen = PackerConfig.GetPreferedPacker();
            if (chosen < 0 || chosen >= PackerConfig.GetPackersCount() ||
                PackerConfig.Move || PackerConfig.GetPackerType(chosen) >= 0)
                return ERROR_NOT_SUPPORTED;
            auto* plugin = Plugins.Get(-PackerConfig.GetPackerType(chosen) - 1);
            if (!plugin || !plugin->SupportCustomPack)
                return ERROR_NOT_SUPPORTED;
            if (!sourceParents.StillOrdinary() || directory != GetDiskPathW())
                return ERROR_INVALID_DATA;
            if (path.empty())
                return ERROR_INVALID_NAME;
            // Relative paths are rooted in the original source panel, not
            // the process CWD. Reject ambiguous drive-relative/root-relative
            // forms and dot segments through the shared native validator.
            const bool absolute = (path.size() >= 3 && path[1] == L':' && path[2] == L'\\') ||
                                  path.compare(0, 2, L"\\\\") == 0;
            if (!absolute)
            {
                if (path.front() == L'\\' || path.find(L':') != std::wstring::npos)
                    return ERROR_INVALID_NAME;
                path = directory + (directory.back() == L'\\' ? L"" : L"\\") + path;
            }
            Salamander::Utf16DiskPath destination;
            if (path.back() == L'\\' ||
                !Salamander::Utf16DiskPath::TryCreateAbsolute(
                    std::u16string(path.begin(), path.end()), destination, validation))
                return ERROR_INVALID_NAME;

            std::wstring targetExtended;
            if (!Salamander::TryMakeExtendedLengthPath(path.c_str(), targetExtended, result))
                return result;
            SourceHandle existing{CreateFileW(targetExtended.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ,
                nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr)};
            if (existing.Value == INVALID_HANDLE_VALUE)
            {
                result = GetLastError();
                if (result != ERROR_FILE_NOT_FOUND)
                    return result;
                result = plugin->TryCreateArchiveW(this, path.c_str(), input.Value, member.c_str());
            }
            else
            {
                if (!plugin->SupportsUnicodeArchiveUpdateW())
                    return ERROR_ALREADY_EXISTS;
                BY_HANDLE_FILE_INFORMATION identity{};
                if (!GetFileInformationByHandle(existing.Value, &identity))
                    return GetLastError();
                if ((identity.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
                    GetFileType(existing.Value) != FILE_TYPE_DISK)
                    return ERROR_NOT_SUPPORTED;

                WIN32_FIND_DATAW targetName{};
                HANDLE targetFind = FindFirstFileW(targetExtended.c_str(), &targetName);
                if (targetFind == INVALID_HANDLE_VALUE)
                    return GetLastError();
                FindClose(targetFind);
                const auto nameStart = path.find_last_of(L'\\') + 1;
                path.replace(nameStart, std::wstring::npos, targetName.cFileName);
                BOOL overwrite = FALSE;
                if (Configuration.CnfrmAddToArchive)
                {
                    char filesDirs[200];
                    ExpandPluralFilesDirs(filesDirs, 200, 1, 0, epfdmNormal, FALSE);
                    char prompt[3 * MAX_PATH];
                    sprintf(prompt, LoadStr(IDS_CONFIRM_ADDTOARCHIVE), "%s", filesDirs);
                    CTruncatedString promptText;
                    std::wstring widePrompt;
                    if (!promptText.Set(prompt, "\x01") ||
                        !Salamander::TryGetUnicodePanelDirectory(promptText.Get(), widePrompt))
                        return ERROR_INVALID_DATA;
                    const auto placeholder = widePrompt.find(L'\x01');
                    if (placeholder == std::wstring::npos || widePrompt.find(L'\x01', placeholder + 1) != std::wstring::npos)
                        return ERROR_INVALID_DATA;
                    widePrompt.replace(placeholder, 1, targetName.cFileName);

                    BOOL dontShow = FALSE;
                    char alias[200];
                    sprintf(alias, "%d\t%s\t%d\t%s",
                        DIALOG_YES, LoadStr(IDS_CONFIRM_ADDTOARCHIVE_ADD),
                        DIALOG_NO, LoadStr(IDS_CONFIRM_ADDTOARCHIVE_OVER));
                    CMessageBox confirm(HWindow,
                        MSGBOXEX_YESNOCANCEL | MSGBOXEX_ESCAPEENABLED | MSGBOXEX_ICONQUESTION | MSGBOXEX_SILENT | MSGBOXEX_HINT,
                        LoadStr(IDS_QUESTION), &promptText, LoadStr(IDS_CONFIRM_ADDTOARCHIVE_NOASK),
                        &dontShow, NULL, 0, NULL, alias, NULL, NULL, &widePrompt);
                    const int answer = confirm.Execute();
                    Configuration.CnfrmAddToArchive = !dontShow;
                    if (answer != IDYES && answer != IDNO)
                        goto chooseArchive;
                    overwrite = answer == IDNO;
                }

                // Open the same identity with delete access inside the extension.
                // A competing file installed after closing this read handle is refused.
                CloseHandle(existing.Value);
                existing.Value = INVALID_HANDLE_VALUE;
                if (!sourceParents.StillOrdinary() || directory != GetDiskPathW())
                    return ERROR_INVALID_DATA;
                result = plugin->TryUpdateArchiveW(this, path.c_str(), input.Value, member.c_str(), identity, overwrite);
            }
            if (result == ERROR_SUCCESS)
            {
                published.swap(path);
                SetSel(FALSE, -1, TRUE);
                PostMessage(HWindow, WM_USER_SELCHANGED, 0, 0);
            }
            return result;
        }();
    }
    catch (const std::bad_alloc&) { error = ERROR_NOT_ENOUGH_MEMORY; }
    catch (...) { error = ERROR_INVALID_DATA; }
    EndStopRefresh();
    if (error == ERROR_SUCCESS)
    {
        const auto slash = published.find_last_of(L'\\');
        if (slash != std::wstring::npos)
        {
            try
            {
                const std::wstring parent = published.substr(0, slash == 2 ? 3 : slash);
                std::string legacy;
                if (Salamander::TryMakeExactAnsiPanelPath(parent, legacy) && legacy.size() < MAX_PATH)
                    MainWindow->PostChangeOnPathNotification(legacy.c_str(), FALSE);
                else
                {
                    if (GetDiskPathW() == parent)
                        MainWindow->PostChangeOnPathNotification(GetPath(), FALSE);
                    if (target && target->Is(ptDisk) && target->GetDiskPathW() == parent)
                        MainWindow->PostChangeOnPathNotification(target->GetPath(), FALSE);
                }
            }
            catch (...) { /* Publication succeeded; notification is best effort. */ }
        }
    }
    else if (error != ERROR_CANCELLED)
        SalMessageBox(HWindow, GetErrorText(error), LoadStr(IDS_PACKTITLE), MB_OK | MB_ICONEXCLAMATION);
}

void CFilesWindow::Pack(CFilesWindow* target, int pluginIndex, const char* pluginName, int delFilesAfterPacking)
{
    CALL_STACK_MESSAGE4("CFilesWindow::Pack(, %d, %s, %d)", pluginIndex, pluginName, delFilesAfterPacking);
    if (Files->Count + Dirs->Count == 0)
        return;

    if (Is(ptDisk))
    {
        bool needsWide = HasUnsupportedLegacyPluginSelection() ||
            (target && target->Is(ptDisk) && (target->HasLongDiskPath() ||
             !Salamander::IsExactAnsiName(target->GetPath(), target->GetDiskPathW().c_str())));
        // UTF-8 ACP does not make the legacy ZIP OEM writer UTF-8-aware.
        if (!needsWide && GetACP() == CP_UTF8)
        {
            const int count = GetSelCount();
            for (int i = 0; i < Dirs->Count + Files->Count; ++i)
            {
                if (!(count ? GetSel(i) != FALSE : i == GetCaretIndex()))
                    continue;
                const CFileData& item = i < Dirs->Count ? Dirs->At(i) : Files->At(i - Dirs->Count);
                for (const unsigned char* p = reinterpret_cast<const unsigned char*>(item.Name); *p; ++p)
                    if (*p >= 0x80)
                    {
                        needsWide = true;
                        break;
                    }
                if (needsWide)
                    break;
            }
        }
        if (needsWide)
        {
            PackUnicodeFile(target, pluginIndex, delFilesAfterPacking);
            return; // never retry a W failure via the legacy packer
        }
    }

    // restore DefaultDir
    MainWindow->UpdateDefaultDir(MainWindow->GetActivePanel() == this);

    BeginStopRefresh(); // the snooper takes a break

    //---  obtain the files and directories to work with
    char subject[MAX_PATH + 100]; // text for the Unpack dialog (that is being unpacked)
    char path[MAX_PATH];
    char text[1000];
    BOOL nameByItem;
    CPanelTmpEnumData data;
    BOOL subDir;
    if (Dirs->Count > 0)
        subDir = (strcmp(Dirs->At(0).Name, "..") == 0);
    else
        subDir = FALSE;
    data.IndexesCount = GetSelCount();
    char expanded[MAX_PATH + 100];
    int files = 0;             // number of selected files
    if (data.IndexesCount > 1) // valid selection
    {
        nameByItem = FALSE;
        data.Indexes = new int[data.IndexesCount];
        if (data.Indexes == NULL)
        {
            TRACE_E(LOW_MEMORY);
            EndStopRefresh(); // the snooper resumes now
            return;
        }
        else
        {
            GetSelItems(data.IndexesCount, data.Indexes);
            int i = data.IndexesCount;
            while (i--)
            {
                BOOL isDir = data.Indexes[i] < Dirs->Count;
                CFileData* f = isDir ? &Dirs->At(data.Indexes[i]) : &Files->At(data.Indexes[i] - Dirs->Count);
                if (!isDir)
                    files++;
            }
        }
        // build the subject for the dialog
        ExpandPluralFilesDirs(expanded, MAX_PATH + 100, files, data.IndexesCount - files, epfdmNormal, FALSE);
    }
    else // take the selected file or directory
    {
        int index;
        if (data.IndexesCount == 0)
        {
            index = GetCaretIndex();
            nameByItem = TRUE; // for compatibility with Sal 2.0
        }
        else
        {
            GetSelItems(1, &index);
            nameByItem = FALSE; // for compatibility with Sal 2.0
        }

        // note about compatibility with 2.0
        // the current implementation is illogical: with a single selected item
        // Salamander behaves differently than with a single focused item, but it has one advantage:
        // the user can choose the suggested file name

        if (subDir && index == 0)
        {
            EndStopRefresh(); // the snooper resumes now
            return;           // nothing to do
        }
        else
        {
            data.Indexes = new int[1];
            if (data.Indexes == NULL)
            {
                TRACE_E(LOW_MEMORY);
                EndStopRefresh(); // the snooper resumes now
                return;
            }
            else
            {
                data.Indexes[0] = index;
                data.IndexesCount = 1;
                // build the subject for the dialog
                BOOL isDir = index < Dirs->Count;
                if (!isDir)
                    files = 1;
                CFileData* f = isDir ? &Dirs->At(index) : &Files->At(index - Dirs->Count);
                AlterFileName(path, f->Name, -1, Configuration.FileNameFormat, 0, index < Dirs->Count);
                strcpy(expanded, LoadStr(isDir ? IDS_QUESTION_DIRECTORY : IDS_QUESTION_FILE));
            }
        }
    }
    sprintf(subject, LoadStr(IDS_PACKTOARCHIVE), expanded);
    CTruncatedString str;
    str.Set(subject, data.IndexesCount > 1 ? NULL : path);

    data.CurrentIndex = 0;
    data.ZIPPath = GetZIPPath();
    data.Dirs = Dirs;
    data.Files = Files;
    data.ArchiveDir = GetArchiveDir();
    lstrcpyn(data.WorkPath, GetPath(), MAX_PATH);
    data.EnumLastDir = NULL;
    data.EnumLastIndex = -1;

    //---  we are packing into a new file, ask for its name
    char fileBuf[MAX_PATH];    // file we will pack into
    char fileBufAlt[MAX_PATH]; // alternative name shown in the Pack dialog combo box

    if (nameByItem) // if only one item (file/directory) is selected, the archive inherits its name
    {
        char* ext = strrchr(path, '.');
        if (data.Indexes[0] < Dirs->Count || ext == NULL) // ".cvspass" is treated as an extension in Windows ...
                                                          //  if (data.Indexes[0] < Dirs->Count || ext == NULL || ext == path)
        {                                                 // subdirectory or no extension
            strcpy(fileBuf, path);
            strcat(fileBuf, ".");
        }
        else
        {
            memcpy(fileBuf, path, ext + 1 - path);
            fileBuf[ext + 1 - path] = 0;
        }
    }
    else
    {
        // build the default archive name
        const char* end = GetPath() + strlen(GetPath());
        if (end > GetPath() && *(end - 1) == '\\')
            end--;
        const char* dir = end;
        char root[MAX_PATH];
        GetRootPath(root, GetPath());
        const char* min = GetPath() + strlen(root);
        while (dir > min && *(dir - 1) != '\\')
            dir--;
        if (dir < end)
        {
            memcpy(fileBuf, dir, end - dir);
            fileBuf[end - dir] = '.';
            fileBuf[end - dir + 1] = 0;
        }
        else
            strcpy(fileBuf, LoadStr(IDS_NEW_ARCHIVE));
    }

    if (pluginIndex != -1)
    {
        int i;
        for (i = 0; i < PackerConfig.GetPackersCount(); i++)
        {
            if (PackerConfig.GetPackerType(i) == -pluginIndex - 1)
            {
                PackerConfig.SetPreferedPacker(i);
                break;
            }
        }
        if (i == PackerConfig.GetPackersCount()) // the requested plugin was not found
        {
            sprintf(subject, LoadStr(IDS_PLUGINPACKERNOTFOUND), pluginName);
            SalMessageBox(HWindow, subject, LoadStr(IDS_PACKTITLE), MB_OK | MB_ICONEXCLAMATION);
            delete[] (data.Indexes);
            EndStopRefresh(); // the snooper resumes now
            return;
        }
    }

    if (PackerConfig.GetPreferedPacker() == -1)
    { // if no preferred packer is set, choose the first one so users do not stare at an empty combo box
        PackerConfig.SetPreferedPacker(0);
    }
    if (PackerConfig.GetPreferedPacker() != -1) // necessary even after Set (it might have failed -> still returns -1)
        strcat(fileBuf, PackerConfig.GetPackerExt(PackerConfig.GetPreferedPacker()));

    strcpy(fileBufAlt, fileBuf);

    if (target->Is(ptDisk))
    {
        // based on the configuration adjust one of the paths so it goes to the target panel
        char* buff = Configuration.UseAnotherPanelForPack ? fileBuf : fileBufAlt;

        if (Configuration.UseAnotherPanelForPack)
            target->UserWorkedOnThisPath = TRUE; // default action = work with the path in the target panel

        int l = (int)strlen(target->GetPath());
        if (l > 0 && target->GetPath()[l - 1] == '\\')
            l--;
        int ll = (int)strlen(buff);
        if (l + 2 + ll < MAX_PATH)
        {
            memmove(buff + l + 1, buff, ll + 1);
            buff[l] = '\\';
            memcpy(buff, target->GetPath(), l);
        }
    }

    // if no item is selected, choose the focused item and store its name
    char temporarySelected[MAX_PATH];
    temporarySelected[0] = 0;
    SelectFocusedItemAndGetName(temporarySelected, MAX_PATH);

    if (delFilesAfterPacking == 1)
        PackerConfig.Move = TRUE;
    if (delFilesAfterPacking == 0 || // Petr: changed the default; the user must always enable deletion because it is too risky
        delFilesAfterPacking == 2)
    {
        PackerConfig.Move = FALSE;
    }

    BOOL first = TRUE;

_PACK_AGAIN:

    CPackDialog dlg(HWindow, fileBuf, fileBufAlt, &str, &PackerConfig);

    // Since Windows Vista Microsoft introduced an odd behavior: quick rename selects only the name without the dot and extension
    // the same code is in another place as well
    int selectionEnd = -1;
    if (first)
    {
        if (!Configuration.QuickRenameSelectAll)
        {
            const char* dot = strrchr(fileBuf, '.');
            if (dot != NULL && dot > fileBuf) // although ".cvspass" is technically an extension in Windows, Explorer selects the entire name, so we do the same
                                              //    if (dot != NULL)
                selectionEnd = (int)(dot - fileBuf);
            dlg.SetSelectionEnd(selectionEnd);
        }
        first = FALSE; // after an error we get the full filename, so select it entirely
    }

    if (dlg.Execute() == IDOK)
    {
        UpdateWindow(MainWindow->HWindow);
        //--- adjust the archive name to its full form
        int errTextID;
        BOOL empty = FALSE;
        char nextFocus[MAX_PATH];
        nextFocus[0] = 0;
        if (SalGetFullName(fileBuf, &errTextID, Is(ptDisk) ? GetPath() : NULL, nextFocus))
        {
            //---  searching for a directory link in the packing source; cannot be combined with "delete files after packing"
            BOOL performPack = TRUE;
            if (PackerConfig.Move)
            {
                int containsDirLinks = 0;
                SetCurrentDirectory(GetPath());
                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);

                GetAsyncKeyState(VK_ESCAPE); // initialize GetAsyncKeyState - see help
                CreateSafeWaitWindow(LoadStr(IDS_ANALYSINGDIRTREEESC), NULL, 3000, TRUE, NULL);

                // try to find the first directory link; if found, simulate an error to stop the search
                char linkName[MAX_PATH];
                linkName[0] = 0;
                ReadDirectoryTree(NULL /* silent mode */, &data, NULL, FALSE, &containsDirLinks, linkName);

                DestroySafeWaitWindow();

                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
                SetCurrentDirectoryToSystem();
                // The directory contains a link and cannot be combined with "delete files after packing":
                // this does not safely handle the case where packing a single file from the directory fails
                // (for example, because the file is locked or access is denied) after entering it via the link.
                // Deleting the whole link is wrong because it would hide that something failed to pack,
                // and deleting everything except one file after traversing the link is also wrong,
                // because it changes the contents of the original directory, which would be reported as a bug
                // because that behavior is unexpected.
                if (containsDirLinks == 1)
                {
                    _snprintf_s(text, _TRUNCATE, LoadStr(IDS_DELFILESAFTERPACKINGNOLINKS), linkName);
                    SalMessageBox(HWindow, text, LoadStr(IDS_PACKTITLE), MB_OK | MB_ICONEXCLAMATION);
                    PackerConfig.Move = FALSE;
                    goto _PACK_AGAIN;
                }
                if (containsDirLinks == 2) // user canceled loading (ESC pressed or closed the wait window)
                    performPack = FALSE;
            }

            //--- confirmation for adding (updating) to an existing archive
            if (performPack && Configuration.CnfrmAddToArchive && FileExists(fileBuf))
            {
                BOOL dontShow = !Configuration.CnfrmAddToArchive;

                char filesDirs[200];
                ExpandPluralFilesDirs(filesDirs, 200, files, data.IndexesCount - files, epfdmNormal, FALSE);

                char buff[3 * MAX_PATH];
                sprintf(buff, LoadStr(IDS_CONFIRM_ADDTOARCHIVE), "%s", filesDirs);

                char* namePart = strrchr(fileBuf, '\\');
                if (namePart != NULL)
                    namePart++;
                else
                    namePart = fileBuf;
                CTruncatedString str2;
                str2.Set(buff, namePart);

                char alias[200];
                sprintf(alias, "%d\t%s\t%d\t%s",
                        DIALOG_YES, LoadStr(IDS_CONFIRM_ADDTOARCHIVE_ADD),
                        DIALOG_NO, LoadStr(IDS_CONFIRM_ADDTOARCHIVE_OVER));
                CMessageBox msgBox(HWindow,
                                   MSGBOXEX_YESNOCANCEL | MSGBOXEX_ESCAPEENABLED | MSGBOXEX_ICONQUESTION | MSGBOXEX_SILENT | MSGBOXEX_HINT,
                                   LoadStr(IDS_QUESTION),
                                   &str2,
                                   LoadStr(IDS_CONFIRM_ADDTOARCHIVE_NOASK),
                                   &dontShow,
                                   NULL, 0, NULL, alias, NULL, NULL);
                int msgBoxRed = msgBox.Execute();
                performPack = (msgBoxRed == IDYES);
                if (msgBoxRed == IDNO) // OVERWRITE
                {
                    ClearReadOnlyAttr(fileBuf); // so it can be deleted...
                    if (!DeleteFile(fileBuf))
                    {
                        DWORD err;
                        err = GetLastError();
                        SalMessageBox(HWindow, GetErrorText(err), LoadStr(IDS_ERROROVERWRITINGFILE), MB_OK | MB_ICONEXCLAMATION);
                        // fall through to _PACK_AGAIN
                    }
                    else
                        performPack = TRUE;
                }
                Configuration.CnfrmAddToArchive = !dontShow;
                if (!performPack)
                    goto _PACK_AGAIN;
            }

            //---  actual packing
            if (performPack)
            {
                SetCurrentDirectory(GetPath());
                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
                if (PackerConfig.ExecutePacker(this, fileBuf, PackerConfig.Move, GetPath(),
                                               PanelEnumDiskSelection, &data))
                { // packing succeeded
                    // if (nextFocus[0] != 0) strcpy(NextFocusName, nextFocus);
                    FocusFirstNewItem = TRUE; // focus also archives renamed by a plugin (e.g. SFX -> archive.exe)

                    SetSel(FALSE, -1, TRUE);                        // explicit redraw
                    PostMessage(HWindow, WM_USER_SELCHANGED, 0, 0); // sel-change notify
                }
                SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
                SetCurrentDirectoryToSystem();

                //---  refresh directories that are not automatically refreshed
                // changes in the directory where the new archive is located
                CutDirectory(fileBuf); // may fail, but we do not handle this case (an extra refresh is harmless)
                MainWindow->PostChangeOnPathNotification(fileBuf, FALSE);
                // moving from disk to archive -> also a change on disk (files/directories removed)
                if (PackerConfig.Move)
                {
                    // changes in the current directory in the panel including its subdirectories
                    MainWindow->PostChangeOnPathNotification(GetPath(), TRUE);
                }
            }
        }
        else
        {
            SalMessageBox(HWindow, LoadStr(errTextID), LoadStr(IDS_PACKTITLE), MB_OK | MB_ICONEXCLAMATION);
            goto _PACK_AGAIN;
        }
    }

    // if we selected an item, deselect it again
    UnselectItemWithName(temporarySelected);

    UpdateWindow(MainWindow->HWindow);
    delete[] (data.Indexes);

    //---  if any Salamander window is active, suspend mode ends
    EndStopRefresh();
}

void CFilesWindow::Unpack(CFilesWindow* target, int pluginIndex, const char* pluginName, const char* unpackMask)
{
    CALL_STACK_MESSAGE4("CFilesWindow::Unpack(, %d, %s, %s)", pluginIndex, pluginName, unpackMask);

    // restore DefaultDir
    MainWindow->UpdateDefaultDir(MainWindow->GetActivePanel() == this);

    int i = GetCaretIndex();
    if (i >= Dirs->Count && i < Dirs->Count + Files->Count)
    {
        BeginStopRefresh();

        CFileData* file = &Files->At(i - Dirs->Count);
        char path[MAX_PATH];
        char pathAlt[MAX_PATH]; // alternate path displayed in the UnPack dialog combo box
        char mask[MAX_PATH];
        char subject[MAX_PATH + 100];
        path[0] = 0;
        pathAlt[0] = 0;
        if (target->Is(ptDisk))
        {
            if (Configuration.UseAnotherPanelForUnpack)
            {
                target->UserWorkedOnThisPath = TRUE; // default action = work with the path in the target panel
                strcpy(path, target->GetPath());
            }
            else
                strcpy(pathAlt, target->GetPath());
        }
        char fileName[MAX_PATH];
        AlterFileName(fileName, file->Name, -1, Configuration.FileNameFormat, 0, FALSE);
        if (Configuration.UseSubdirNameByArchiveForUnpack)
        {
            int i2;
            for (i2 = 0; i2 < 2; i2++) // for path and pathAlt
            {
                char* buff = (i2 == 0) ? path : pathAlt;
                int l = (int)strlen(buff);
                if (l + (l > 0 && buff[l - 1] != '\\' ? 1 : 0) + (file->Ext - file->Name) - (*file->Ext == 0 ? 0 : 1) < MAX_PATH)
                {
                    if (l > 0 && buff[l - 1] != '\\')
                        buff[l++] = '\\';
                    memcpy(buff + l, fileName, file->Ext - file->Name);
                    buff[l + (file->Ext - file->Name) - (*file->Ext == 0 ? 0 : 1)] = 0;
                }
                else
                    TRACE_E("CFilesWindow::Unpack(): too long path to add archive name!");
            }
        }
        if (unpackMask != NULL)
            lstrcpyn(mask, unpackMask, MAX_PATH);
        else
            strcpy(mask, "*.*");
        CTruncatedString str;
        str.Set(LoadStr(IDS_UNPACKARCHIVE), fileName);

        if (pluginIndex != -1)
        {
            int i2;
            for (i2 = 0; i2 < UnpackerConfig.GetUnpackersCount(); i2++)
            {
                if (UnpackerConfig.GetUnpackerType(i2) == -pluginIndex - 1)
                {
                    UnpackerConfig.SetPreferedUnpacker(i2);
                    break;
                }
            }
            if (i2 == UnpackerConfig.GetUnpackersCount()) // the requested plugin was not found
            {
                sprintf(subject, LoadStr(IDS_PLUGINUNPACKERNOTFOUND), pluginName);
                SalMessageBox(HWindow, subject, LoadStr(IDS_ERRORUNPACK), MB_OK | MB_ICONEXCLAMATION);
                EndStopRefresh(); // the snooper resumes now
                return;
            }
        }
        else // choose the unpacker based on the extension
        {
            CMaskGroup tmpmask;
            if (UnpackerConfig.GetPreferedUnpacker() == -1)
            { // if none is preferred, pick the first one (so users do not stare at an empty combo box)
                UnpackerConfig.SetPreferedUnpacker(0);
            }
            if (UnpackerConfig.GetPreferedUnpacker() != -1)
            {
                tmpmask.SetMasksString(UnpackerConfig.GetUnpackerExt(UnpackerConfig.GetPreferedUnpacker()), TRUE);
            }
            else
            {
                tmpmask.SetMasksString("", TRUE);
            }
            int errpos = 0;
            tmpmask.PrepareMasks(errpos);
            if (!tmpmask.AgreeMasks(file->Name, file->Ext))
            {
                int i2;
                for (i2 = 0; i2 < UnpackerConfig.GetUnpackersCount(); i2++)
                {
                    tmpmask.SetMasksString(UnpackerConfig.GetUnpackerExt(i2), TRUE);
                    tmpmask.PrepareMasks(errpos);
                    if (tmpmask.AgreeMasks(file->Name, file->Ext))
                    {
                        UnpackerConfig.SetPreferedUnpacker(i2);
                        break;
                    }
                }
            }
        }
        BOOL delArchiveWhenDone = FALSE;
    DO_AGAIN:

        if (CUnpackDialog(HWindow, path, pathAlt, mask, &str, &UnpackerConfig, &delArchiveWhenDone).Execute() == IDOK)
        {
            UpdateWindow(MainWindow->HWindow);
            //--- adjust the archive name to its full form
            int errTextID;
            char nextFocus[MAX_PATH];
            nextFocus[0] = 0;
            const char* text = NULL;
            if (!SalGetFullName(path, &errTextID, Is(ptDisk) ? GetPath() : NULL, nextFocus))
            {
                if (errTextID == IDS_EMPTYNAMENOTALLOWED)
                    strcpy(path, GetPath());
                else
                    text = LoadStr(errTextID);
            }
            if (text == NULL)
            {
                int l = (int)strlen(GetPath());
                if (l > 0 && GetPath()[l - 1] == '\\')
                    l--;
                memcpy(subject, GetPath(), l);
                sprintf(subject + l, "\\%s", file->Name);
                char newDir[MAX_PATH];
                if (CheckAndCreateDirectory(path, NULL, TRUE, NULL, 0, newDir, FALSE, TRUE))
                {
                    // launch the unpacker
                    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);
                    CDynamicStringImp archiveVolumes;
                    if (!UnpackerConfig.ExecuteUnpacker(MainWindow->HWindow, this, subject, mask,
                                                        path, delArchiveWhenDone,
                                                        delArchiveWhenDone ? &archiveVolumes : NULL))
                    {
                        if (newDir[0] != 0)
                            RemoveEmptyDirs(newDir);
                    }
                    else // unpacking succeeded (no Cancel; Skip may have occurred)
                    {
                        if (delArchiveWhenDone && archiveVolumes.Length > 0)
                        {
                            char* name = archiveVolumes.Text;
                            BOOL skipAll = FALSE;
                            do
                            {
                                if (*name != 0)
                                {
                                    while (1)
                                    {
                                        ClearReadOnlyAttr(name); // allow deletion of read-only files too
                                        if (!DeleteFile(name) && !skipAll)
                                        {
                                            DWORD err = GetLastError();
                                            if (err == ERROR_FILE_NOT_FOUND)
                                                break; // if the user has already deleted the file, everything is OK
                                            int res = (int)CFileErrorDlg(MainWindow->HWindow, LoadStr(IDS_ERRORDELETINGFILE), name, GetErrorText(err)).Execute();
                                            if (res == IDB_SKIPALL)
                                                skipAll = TRUE;
                                            if (res == IDB_SKIPALL || res == IDB_SKIP)
                                                break;           // skip
                                            if (res == IDCANCEL) // cancel
                                            {
                                                name = archiveVolumes.Text + archiveVolumes.Length - 1;
                                                nextFocus[0] = 0; // keep the cursor on the archive, do not jump to the directory with the unpacked archive
                                                break;
                                            }
                                            // let IDRETRY attempt the next loop iteration
                                        }
                                        else
                                            break; // deleted
                                    }
                                }
                                name = name + strlen(name) + 1;
                            } while (name - archiveVolumes.Text < archiveVolumes.Length);
                        }
                        if (nextFocus[0] != 0)
                        {
                            strcpy(NextFocusName, nextFocus);
                            PostMessage(HWindow, WM_USER_DONEXTFOCUS, 0, 0); // it is a directory, must be
                        }
                    }
                    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);

                    //---  refresh directories that are not automaticallyrefreshed
                    // change in the directory containing the archive (should not happen during unpack,
                    // but refresh anyway)
                    MainWindow->PostChangeOnPathNotification(GetPath(), FALSE);
                    if (newDir[0] != 0) // some new subdirectories were created along the path
                    {
                        CutDirectory(newDir); // should always work (path to the first newly created directory)
                        // changes in the directory where the first new subdirectory was created
                        MainWindow->PostChangeOnPathNotification(newDir, TRUE);
                    }
                    else
                    {
                        // changes in the directory where files were unpacked
                        MainWindow->PostChangeOnPathNotification(path, TRUE);
                    }
                }
                else
                {
                    if (newDir[0] != 0)
                    {
                        CutDirectory(newDir); // should always work (path to the first newly created directory)

                        //--- refresh directories that are not refreshed automatically
                        // if directory creation failed, report the changes immediately (the user may
                        // choose a completely different path next time); the newly created path is not removed (almost dead code)
                        MainWindow->PostChangeOnPathNotification(newDir, TRUE);
                    }
                    goto DO_AGAIN;
                }
            }
            else
            {
                SalMessageBox(HWindow, text, LoadStr(IDS_ERRORUNPACK), MB_OK | MB_ICONEXCLAMATION);
                goto DO_AGAIN;
            }
        }
        UpdateWindow(MainWindow->HWindow);

        //---  if any Salamander window is active, suspend mode ends
        EndStopRefresh();
    }
}

// countSizeMode - 0 normal calculation, 1 for the selected item, 2 for all subdirectories
void CFilesWindow::CalculateOccupiedZIPSpace(int countSizeMode)
{
    CALL_STACK_MESSAGE2("CFilesWindow::CalculateOccupiedZIPSpace(%d)", countSizeMode);
    if (Is(ptZIPArchive) && (ValidFileData & VALID_DATA_SIZE)) // only if CFileData::Size is valid (sizes defined via plugin data are unlikely for archives, so we ignore them here for now)
    {
        BeginStopRefresh(); // the snooper will wait

        TDirectArray<CQuadWord> sizes(200, 400);
        CQuadWord totalSize(0, 0); // calculated size
        int files = 0;
        int dirs = 0;

        int selIndex = -1;
        BOOL upDir;
        if (Dirs->Count > 0)
            upDir = (strcmp(Dirs->At(0).Name, "..") == 0);
        else
            upDir = FALSE;
        int count = GetSelCount();
        if (countSizeMode == 0 && count != 0 || countSizeMode == 2) // valid selection
        {
            if (countSizeMode == 2)
                count = Dirs->Count - (upDir ? 1 : 0);
            int* indexes = new int[count];
            if (indexes == NULL)
            {
                TRACE_E(LOW_MEMORY);
                EndStopRefresh(); // the snooperresumes now
                return;
            }
            else
            {
                if (countSizeMode == 2)
                {
                    int i = (upDir ? 1 : 0);
                    int j;
                    for (j = 0; j < count; j++)
                        indexes[j] = i++;
                }
                else
                    GetSelItems(count, indexes);
                int i = count;
                while (i--)
                {
                    CFileData* f = (indexes[i] < Dirs->Count) ? &Dirs->At(indexes[i]) : &Files->At(indexes[i] - Dirs->Count);
                    if (indexes[i] < Dirs->Count)
                    {
                        f->SizeValid = 1;
                        f->Size = GetArchiveDir()->GetDirSize(GetZIPPath(), f->Name, &dirs, &files, &sizes);
                        totalSize += f->Size;
                        dirs++;
                    }
                    else
                    {
                        sizes.Add(f->Size); // adding errors are handled only in the output dialog
                        totalSize += f->Size;
                        files++;
                    }
                }
            }
            delete[] (indexes);
        }
        else // Use the selected file or directory
        {
            selIndex = GetCaretIndex();
            if (upDir && selIndex == 0)
            {
                EndStopRefresh(); // the snooper resumes now
                return;           // nothing to do
            }
            else
            {
                if (countSizeMode == 0)
                {
                    SetSel(TRUE, selIndex);
                    PostMessage(HWindow, WM_USER_SELCHANGED, 0, 0);
                }
                CFileData* f = (selIndex < Dirs->Count) ? &Dirs->At(selIndex) : &Files->At(selIndex - Dirs->Count);
                if (selIndex < Dirs->Count)
                {
                    f->SizeValid = 1;
                    f->Size = GetArchiveDir()->GetDirSize(GetZIPPath(), f->Name, &dirs, &files, &sizes);
                    totalSize += f->Size;
                    dirs++;
                }
                else
                {
                    sizes.Add(f->Size); // adding errors are handled only in the output dialog
                    totalSize += f->Size;
                    files++;
                }
            }
        }

        // sort if we counted over more than one selected directory or over all of them
        if (((countSizeMode == 0 && dirs > 1) || countSizeMode == 2) && SortType == stSize)
        {
            ChangeSortType(stSize, FALSE, TRUE);
        }
        RefreshListBox(-1, -1, FocusedIndex, FALSE, FALSE); // recalculate column widths
        if (countSizeMode == 0)
        {
            CSizeResultsDlg(HWindow, totalSize, CQuadWord(-1, -1), CQuadWord(-1, -1),
                            files, dirs, &sizes)
                .Execute();
            //      CZIPSizeResultsDlg(HWindow, totalSize, files, dirs).Execute();
        }
        if (selIndex != -1 && countSizeMode == 0)
        {
            SetSel(FALSE, selIndex);
            PostMessage(HWindow, WM_USER_SELCHANGED, 0, 0);
        }
        RepaintListBox(DRAWFLAG_DIRTY_ONLY | DRAWFLAG_SKIP_VISTEST);
        UpdateWindow(MainWindow->HWindow);

        EndStopRefresh(); // the snooper resumes now
    }
}

void CFilesWindow::AcceptChangeOnPathNotification(const char* path, BOOL includingSubdirs)
{
    CALL_STACK_MESSAGE3("CFilesWindow::AcceptChangeOnPathNotification(%s, %d)",
                        path, includingSubdirs);

    BOOL refresh = FALSE;
    if (Is(ptDisk) && (HasLongDiskPath() || strlen(path) >= MAX_PATH))
    {
        std::wstring changedPath;
        refresh = Salamander::TryGetUnicodePanelDirectory(path, changedPath) &&
                  Salamander::UnicodePanelPathAffected(changedPath, GetDiskPathW(), includingSubdirs != FALSE);
    }
    else if ((Is(ptDisk) || Is(ptZIPArchive)) && (!AutomaticRefresh || GetNetworkDrive()))
    {
        // test the equality of paths or at least their prefix (we only care about disk paths,
        // FS paths in 'path' are automatically excluded because they can never match GetPath())
        char path1[MAX_PATH];
        char path2[MAX_PATH];
        lstrcpyn(path1, path, MAX_PATH);
        lstrcpyn(path2, GetPath(), MAX_PATH); // for archives this is the path to the archive
        SalPathRemoveBackslash(path1);
        SalPathRemoveBackslash(path2);
        int len1 = (int)strlen(path1);
        refresh = !includingSubdirs && StrICmp(path1, path2) == 0 ||       // exact match
                  includingSubdirs && StrNICmp(path1, path2, len1) == 0 && // prefix match
                      (path2[len1] == 0 || path2[len1] == '\\');
        if (Is(ptDisk) && !refresh && CutDirectory(path1)) // not applicable to archives
        {
            SalPathRemoveBackslash(path1);
            // on NTFS the last subdirectory timestamp also changes (unfortunately visible only after entering
            // that subdirectory, but perhaps it will be fixed eventually, so refresh proactively)
            refresh = StrICmp(path1, path2) == 0;
        }
    }
    else
    {
        if (Is(ptPluginFS) && GetPluginFS()->NotEmpty()) // send a notification to the FS
        {
            // the EnterPlugin+LeavePlugin section must be exposed up to here (not wrapped inside the interface)
            EnterPlugin();
            GetPluginFS()->AcceptChangeOnPathNotification(GetPluginFS()->GetPluginFSName(), path, includingSubdirs);
            LeavePlugin();
        }
    }

    if (refresh)
    {
        HANDLES(EnterCriticalSection(&TimeCounterSection));
        int t1 = MyTimeCounter++;
        HANDLES(LeaveCriticalSection(&TimeCounterSection));
        PostMessage(HWindow, WM_USER_REFRESH_DIR, 0, t1);
    }
    else if (Is(ptDisk) &&                  // only disks have free space (archives do not and FS is handled elsewhere)
        HasTheSameRootPath(path, GetPath()) // same root -> possible change in free disk space size

        /* && (!AutomaticRefresh ||  // commented out because notifications do not arrive for subdirectory changes on auto-refreshed paths causing the free space info to remain invalid
       !IsTheSamePath(path, GetPath()))*/
        ) // this path is not monitored for changes -> refresh will definitely not arrive
    {
        RefreshDiskFreeSpace(TRUE, TRUE);
    }
}

void CFilesWindow::IconOverlaysChangedOnPath(const char* path)
{
    //  if ((int)(GetTickCount() - NextIconOvrRefreshTime) < 0)
    //    TRACE_I("CFilesWindow::IconOverlaysChangedOnPath: skipping notification for: " << path);
    if ((int)(GetTickCount() - NextIconOvrRefreshTime) >= 0 &&             // refresh of icon overlays occurs at NextIconOvrRefreshTime; before that it makes no sense to track changes
        !IconOvrRefreshTimerSet && !NeedIconOvrRefreshAfterIconsReading && // icon overlay refresh not scheduled yet
        Configuration.EnableCustomIconOverlays && Is(ptDisk) &&
        (UseSystemIcons || UseThumbnails) && IconCache != NULL &&
        IsTheSamePath(path, GetPath()))
    {
        DWORD elapsed = GetTickCount() - LastIconOvrRefreshTime;
        if (elapsed < ICONOVR_REFRESH_PERIOD) // wait before the next icon overlay refresh so we do not refresh too often
        {
            // TRACE_I("CFilesWindow::IconOverlaysChangedOnPath: setting timer for refresh");
            if (SetTimer(HWindow, IDT_ICONOVRREFRESH, max(200, ICONOVR_REFRESH_PERIOD - elapsed), NULL))
            {
                IconOvrRefreshTimerSet = TRUE;
                return;
            }
            // if the timer fails, attempt an immediate refresh...
        }
        // try to refresh immediately (as long as it didn't come too soon after the previous one)
        if (!IconCacheValid) // refresh after icon loading completes (icons may or may not load correctly)
        {
            // TRACE_I("CFilesWindow::IconOverlaysChangedOnPath: delaying refresh till end of reading of icons");
            NeedIconOvrRefreshAfterIconsReading = TRUE;
        }
        else // refresh immediately
        {
            // TRACE_I("CFilesWindow::IconOverlaysChangedOnPath: doing refresh: sleeping icon reader");
            SleepIconCacheThread();
            WaitOneTimeBeforeReadingIcons = 200; // during this time the icon reader waits before starting overlay loading; subsequent notifications from Tortoise SVN within 200 ms can be ignored
            LastIconOvrRefreshTime = GetTickCount();
            NextIconOvrRefreshTime = LastIconOvrRefreshTime + WaitOneTimeBeforeReadingIcons;
            WakeupIconCacheThread();
            // TRACE_I("CFilesWindow::IconOverlaysChangedOnPath: doing refresh: icon reader is awake again");
        }
    }
}

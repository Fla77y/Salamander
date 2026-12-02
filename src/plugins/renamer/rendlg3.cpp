// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "precomp.h"
#include "cross_root_move.h"

BOOL CRenamerDialog::MoveFile(const WCHAR* sourceName, const WCHAR* targetName, const WCHAR* newPart,
                              BOOL overwrite, BOOL isDir, BOOL& skip)
{
    
    // create the path
    WCHAR dir[32768];
    wcscpy(dir, targetName);
    RenamerWide::CutDirectory(dir);
    if (!CheckAndCreateDirectory(dir, dir + (newPart - targetName), skip))
        return FALSE;

    // perform the move
    if (RenamerWide::SameRoot(sourceName, targetName))
    {
        while (1)
        {
            DWORD err = 0;
            if (RenamerWide::IdentityCompare(sourceName, targetName) == 0 &&
                    wcscmp(
                        RenamerWide::FileName(sourceName),
                        RenamerWide::FileName(targetName)) == 0 ||
                RenamerWide::Move(sourceName, targetName, &err))
                return TRUE; // success

            if ((err == ERROR_ALREADY_EXISTS || err == ERROR_FILE_EXISTS) &&
                RenamerWide::IdentityCompare(sourceName, targetName) != 0)
            {
                DWORD attr = RenamerWide::Attributes(targetName);
                if (attr != 0xFFFFFFFF && attr & FILE_ATTRIBUTE_DIRECTORY) // cannot overwrite a directory
                {
                    return FileError(HWindow, targetName,
                                     isDir ? IDS_DIRDIR : IDS_FILEDIR,
                                     FALSE, &skip, &SkipAllFileDir, IDS_ERROR);
                }

                if (!overwrite &&
                    !FileOverwrite(HWindow, targetName, NULL, sourceName, NULL, -1,
                                   IDS_CNFRM_SHOVERWRITE, IDS_OVEWWRITETITLE, &skip, &Silent))
                    return FALSE;

                // Existing confirmed-overwrite contract: BuildScript sets
                // 'overwrite' only after FileOverwrite accepts the target;
                // a racing target goes through the same confirmation above.
                // The unchanged AdvancedOverwrite* host tests explicitly
                // click Yes and require both originals after a locked-source
                // failure. Replace the old delete-then-rename for regular
                // files with one kernel rename so that failure keeps target
                // bytes. This does not enable unconfirmed overwrites.
                if (!isDir)
                {
                    const auto from = RenamerWide::ApiPath(sourceName);
                    const auto to = RenamerWide::ApiPath(targetName);
                    while (true)
                    {
                        RenamerWide::ClearReadOnly(targetName);
                        if (MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING))
                            return TRUE;
                        const DWORD error = GetLastError();
                        if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_READONLY))
                            SetFileAttributesW(to.c_str(), attr);
                        SetLastError(error);
                        if (!FileError(HWindow, sourceName, IDS_MOVEERROR, TRUE, &skip, &SkipAllMove, IDS_ERROR))
                            return FALSE;
                    }
                }
                RenamerWide::ClearReadOnly(targetName); // so it can be deleted ...
                while (1)
                {
                    if (DeleteFileW(RenamerWide::ApiPath(targetName).c_str()))
                        break;

                    if (!FileError(HWindow, targetName, IDS_OVERWRITEERROR,
                                   TRUE, &skip, &SkipAllOverwrite, IDS_ERROR))
                        return FALSE;
                }
            }
            else
            {
                if (!FileError(HWindow, sourceName, IDS_MOVEERROR,
                               TRUE, &skip, &SkipAllMove, IDS_ERROR))
                    return FALSE;
            }
        }
    }
    else
    {
        if (isDir)
        {
            TRACE_E("Error in the script.");
            return skip = FALSE;
        }
        for (;;)
        {
            DWORD error = ERROR_SUCCESS;
            bool copied = false;
            if (RenamerWide::MoveAcrossRootsToNewFile(sourceName, targetName, copied, error))
                return TRUE;
            if (!copied && (error == ERROR_FILE_EXISTS || error == ERROR_ALREADY_EXISTS))
                break; // The existing dialog still owns overwrite consent.
            SetLastError(error);
            if (copied)
                return FileError(HWindow, sourceName, IDS_DELETEERROR,
                                 FALSE, &skip, &SkipAllDeleteErr, IDS_ERROR);
            if (!FileError(HWindow, sourceName, IDS_MOVEERROR,
                           TRUE, &skip, &SkipAllMove, IDS_ERROR))
                return FALSE;
        }
        if (!CopyFile(sourceName, targetName, overwrite, skip))
            return FALSE;
        // we still need to clean up the file from the sources
        RenamerWide::ClearReadOnly(sourceName); // so it can be deleted ...
        while (1)
        {
            if (DeleteFileW(RenamerWide::ApiPath(sourceName).c_str()))
                break;

            if (!FileError(HWindow, sourceName, IDS_DELETEERROR,
                           TRUE, &skip, &SkipAllDeleteErr, IDS_ERROR))
                return FALSE; // a remaining source is never a successful move
        }
        return TRUE;
    }
}

BOOL CRenamerDialog::CheckAndCreateDirectory(WCHAR* directory, WCHAR* newPart, BOOL& skip)
{
    
    WIN32_FIND_DATAW fd;
    HANDLE f;
    WCHAR* directoryEnd = directory + wcslen(directory);

    // skip drives
    WCHAR *start = directory, *end;
    if (start[0] == L'\\' && start[1] == L'\\') // UNC
    {
        start += 2;
        while (*start != 0 && *start != L'\\')
            start++;
        if (*start != 0)
            start++; // '\\'
        while (*start != 0 && *start != L'\\')
            start++;
        start++;
    }
    else
        start += 3;

    start = max(start, newPart);

    // existing part
    while (start < directoryEnd)
    {
        end = (WCHAR*)RenamerWide::GetNextPathComponent(start);
        *end = 0;
        f = FindFirstFileW(RenamerWide::ApiPath(directory).c_str(), &fd);
        if (f == INVALID_HANDLE_VALUE)
            goto CREATE_PATH;
        else
        {
            FindClose(f);
            // adjust the case of the name
            if (wcscmp(start, fd.cFileName))
            {
                WCHAR old[32768];
                wmemcpy(old, directory, start - directory);
                wcscpy(old + (start - directory), fd.cFileName);
                while (1)
                {
                    if (RenamerWide::Move(old, directory, NULL))
                    {
                        if (!Undoing)
                            UndoStack.Add(new CUndoStackEntry(directory, old, NULL, FALSE, FALSE));
                        break;
                    }

                    if (!FileError(HWindow, old, IDS_DIRCASEERROR,
                                   TRUE, &skip, &SkipAllDirChangeCase, IDS_ERROR))
                    {
                        if (!skip)
                            return FALSE;
                        break;
                    }
                }
            }
        }
        *end = L'\\';
        start = end + 1;
    }
    // non-existing part
    while (start < directoryEnd)
    {
        end = (WCHAR*)RenamerWide::GetNextPathComponent(start);
        *end = 0;
    CREATE_PATH:

        while (1)
        {
            if (CreateDirectoryW(RenamerWide::ApiPath(directory).c_str(), NULL))
            {
                if (!Undoing)
                    UndoStack.Add(new CUndoStackEntry(directory, NULL, NULL, FALSE, FALSE));
                break;
            }

            if (!FileError(HWindow, directory, IDS_CREATEDIR,
                           TRUE, &skip, &SkipAllCreateDir, IDS_ERROR))
                return FALSE;
        }
        *end = L'\\';
        start = end + 1;
    }
    return TRUE;
}

BOOL CRenamerDialog::CopyFile(const WCHAR* sourceName, const WCHAR* targetName, BOOL overwrite,
                              BOOL& skip)
{
    
    BYTE buffer[OPERATION_BUFFER];

    CQuadWord operationDone;

COPY_AGAIN:

    operationDone.Set(0, 0);
    HANDLE in;

    while (1)
    {
        in = CreateFileW(RenamerWide::ApiPath(sourceName).c_str(), GENERIC_READ,
                        FILE_SHARE_READ, NULL,
                        OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
        if (in != INVALID_HANDLE_VALUE)
        {
            DWORD streamError;
            if (!RenamerWide::FileHasNoNamedStreams(in, streamError))
            {
                CloseHandle(in);
                SetLastError(streamError);
                return FileError(HWindow, sourceName, IDS_MOVEERROR,
                                 FALSE, &skip, &SkipAllMove, IDS_ERROR);
            }
            HANDLE out;
            while (1)
            {
                out = CreateFileW(RenamerWide::ApiPath(targetName).c_str(), GENERIC_WRITE, 0, NULL,
                                 CREATE_NEW, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
                if (out != INVALID_HANDLE_VALUE)
                {
                COPY:

                    DWORD readed;
                    while (1)
                    {
                        if (ReadFile(in, buffer, OPERATION_BUFFER, &readed, NULL))
                        {
                            DWORD writen;
                            if (readed == 0)
                                break; // EOF

                            while (1)
                            {
                                if (WriteFile(out, buffer, readed, &writen, NULL) &&
                                    readed == writen)
                                    break;

                                while (1)
                                {
                                    if (!FileError(HWindow, targetName, IDS_WRITEERROR,
                                                   TRUE, &skip, &SkipAllBadWrite, IDS_ERROR))
                                    {
                                        if (in != NULL)
                                            CloseHandle(in);
                                        if (out != NULL)
                                            CloseHandle(out);
                                        DeleteFileW(RenamerWide::ApiPath(targetName).c_str());
                                        return FALSE;
                                    }

                                    // retry
                                    if (out != NULL)
                                        CloseHandle(out); // close the invalid handle
                                    out = CreateFileW(RenamerWide::ApiPath(targetName).c_str(), GENERIC_WRITE, 0, NULL,
                                                     OPEN_ALWAYS, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
                                    if (out != INVALID_HANDLE_VALUE) // opened, now set the offset
                                    {
                                        CQuadWord size;
                                        DWORD err;
                                        if (!SG->SalGetFileSize(out, size, err) ||
                                            size < operationDone)
                                        { // cannot get the size or the file is too small, start over
                                            CloseHandle(in);
                                            CloseHandle(out);
                                            DeleteFileW(RenamerWide::ApiPath(targetName).c_str());
                                            goto COPY_AGAIN;
                                        }
                                        else // success (the file is large enough), set the offset
                                        {
                                            LONG lo, hi;
                                            lo = operationDone.LoDWord;
                                            hi = operationDone.HiDWord;
                                            lo = SetFilePointer(out, lo, &hi, FILE_BEGIN);
                                            if (lo == 0xFFFFFFFF && GetLastError() != NO_ERROR ||
                                                lo != (LONG)operationDone.LoDWord ||
                                                hi != (LONG)operationDone.HiDWord)
                                            { // cannot set the offset, start over
                                                CloseHandle(in);
                                                CloseHandle(out);
                                                DeleteFileW(RenamerWide::ApiPath(targetName).c_str());
                                                goto COPY_AGAIN;
                                            }
                                            break;
                                        }
                                    }
                                    else // cannot open it, the problem persists ...
                                    {
                                        out = NULL;
                                    }
                                }
                            }

                            operationDone.Value += readed;
                        }
                        else
                        {
                            while (1)
                            {
                                if (!FileError(HWindow, targetName, IDS_READERROR,
                                               TRUE, &skip, &SkipAllBadRead, IDS_ERROR))
                                {
                                    if (in != NULL)
                                        CloseHandle(in);
                                    if (out != NULL)
                                        CloseHandle(out);
                                    DeleteFileW(RenamerWide::ApiPath(targetName).c_str());
                                    return FALSE;
                                }

                                if (in != NULL)
                                    CloseHandle(in); // close the invalid handle
                                in = CreateFileW(RenamerWide::ApiPath(sourceName).c_str(), GENERIC_READ,
                                                FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                                                OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
                                if (in != INVALID_HANDLE_VALUE) // opened, now set the offset
                                {
                                    CQuadWord size;
                                    DWORD err;
                                    if (!SG->SalGetFileSize(out, size, err) ||
                                        size < operationDone)
                                    { // cannot get the size or the file is too small, start over
                                        CloseHandle(in);
                                        CloseHandle(out);
                                        DeleteFileW(RenamerWide::ApiPath(targetName).c_str());
                                        goto COPY_AGAIN;
                                    }
                                    else // success (the file is large enough), set the offset
                                    {
                                        LONG lo, hi;
                                        lo = operationDone.LoDWord;
                                        hi = operationDone.HiDWord;
                                        lo = SetFilePointer(in, lo, &hi, FILE_BEGIN);
                                        if (lo == 0xFFFFFFFF && GetLastError() != NO_ERROR ||
                                            lo != (LONG)operationDone.LoDWord ||
                                            hi != (LONG)operationDone.HiDWord)
                                        { // cannot set the offset, start over
                                            CloseHandle(in);
                                            CloseHandle(out);
                                            DeleteFileW(RenamerWide::ApiPath(targetName).c_str());
                                            goto COPY_AGAIN;
                                        }
                                        break;
                                    }
                                }
                                else // cannot open it, the problem persists ...
                                {
                                    in = NULL;
                                }
                            }
                        }
                    }

                    FILETIME creation, lastAccess, lastWrite;
                    GetFileTime(in, &creation, &lastAccess, &lastWrite);
                    SetFileTime(out, &creation, &lastAccess, &lastWrite);

                    CloseHandle(in);
                    CloseHandle(out);

                    DWORD attr;
                    attr = RenamerWide::Attributes(sourceName);
                    if (attr != -1)
                        SetFileAttributesW(RenamerWide::ApiPath(targetName).c_str(), attr | FILE_ATTRIBUTE_ARCHIVE);
                    return TRUE;
                }
                else
                {
                    DWORD err = GetLastError();
                    DWORD attr = RenamerWide::Attributes(targetName);
                    if (err == ERROR_FILE_EXISTS || err == ERROR_ALREADY_EXISTS)
                    {
                        // overwrite the file?
                        if (!overwrite &&
                            !FileOverwrite(HWindow, targetName, NULL, sourceName, NULL, attr,
                                           IDS_CNFRM_SHOVERWRITE, IDS_OVEWWRITETITLE, &skip, &Silent))
                        {
                            CloseHandle(in);
                            return FALSE;
                        }

                        const HANDLE previousTarget = CreateFileW(RenamerWide::ApiPath(targetName).c_str(),
                            FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                            NULL, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, NULL);
                        const DWORD openError = previousTarget == INVALID_HANDLE_VALUE ? GetLastError() : ERROR_SUCCESS;
                        if (previousTarget != INVALID_HANDLE_VALUE)
                        {
                            const bool safe = RenamerWide::FileHasNoNamedStreams(previousTarget, streamError);
                            CloseHandle(previousTarget);
                            if (!safe)
                            {
                                CloseHandle(in);
                                SetLastError(streamError);
                                return FileError(HWindow, targetName, IDS_OVERWRITEERROR,
                                                 FALSE, &skip, &SkipAllOverwrite, IDS_ERROR);
                            }
                        }
                        else
                        {
                            CloseHandle(in);
                            SetLastError(openError);
                            return FileError(HWindow, targetName, IDS_OPENFILEERROR,
                                             FALSE, &skip, &SkipAllOpenOut, IDS_ERROR);
                        }

                        // so it can be overwritten
                        BOOL readonly = FALSE;
                        if (attr != 0xFFFFFFFF && (attr & FILE_ATTRIBUTE_READONLY))
                        {
                            readonly = TRUE;
                            SetFileAttributesW(RenamerWide::ApiPath(targetName).c_str(), attr & (~FILE_ATTRIBUTE_READONLY));
                        }

                        out = CreateFileW(RenamerWide::ApiPath(targetName).c_str(), GENERIC_WRITE, 0, NULL,
                                         OPEN_ALWAYS, FILE_FLAG_SEQUENTIAL_SCAN, NULL);

                        if (out != INVALID_HANDLE_VALUE)
                        {
                            // write from the start of the file (this seek was forced by Windows XP)
                            SetFilePointer(out, 0, NULL, FILE_BEGIN);

                            SetEndOfFile(out); // reset the file length to zero
                            goto COPY;
                        }
                        else
                        {
                            err = GetLastError();
                            if (readonly)
                                SetFileAttributesW(RenamerWide::ApiPath(targetName).c_str(), attr);
                            goto NORMAL_ERROR;
                        }
                    }
                    else // plain error
                    {
                    NORMAL_ERROR:

                        if (!FileError(HWindow, targetName, IDS_OPENFILEERROR,
                                       TRUE, &skip, &SkipAllOpenOut, IDS_ERROR))
                        {
                            CloseHandle(in);
                            return FALSE;
                        }
                    }
                }
            }
        }
        else
        {
            if (!FileError(HWindow, sourceName, IDS_OPENFILEERROR,
                           TRUE, &skip, &SkipAllOpenIn, IDS_ERROR))
                return FALSE;
        }
    }
}

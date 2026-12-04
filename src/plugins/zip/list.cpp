// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "precomp.h"
#include <crtdbg.h>
#include <ostream>
#include <commctrl.h>
#include <tchar.h>
#include <memory>
#include "../../common/win32_long_path.h"

#include "spl_com.h"
#include "spl_base.h"
#include "spl_gen.h"
#include "spl_arc.h"
#include "spl_menu.h"
#include "dbg.h"

#include "array2.h"

#include "selfextr/comdefs.h"

#include "config.h"
#include "typecons.h"
#include "zip.rh2"
#include "chicon.h"
#include "common.h"
#include "list.h"

DWORD CZipList::ListMembersW(const WCHAR* path, SalamanderSdk::UnicodeArchiveMemberSinkV1 sink, void* context)
{
    if (!path || !sink)
        return ERROR_INVALID_PARAMETER;

    std::wstring extended;
    DWORD error = ERROR_SUCCESS;
    if (!Salamander::TryMakeExtendedLengthPath(path, extended, error))
        return error;

    auto* file = static_cast<CFile*>(calloc(1, sizeof(CFile)));
    if (!file)
        return ERROR_NOT_ENOUGH_MEMORY;
    file->File = CreateFileW(extended.c_str(), GENERIC_READ, FILE_SHARE_READ,
                             NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (file->File == INVALID_HANDLE_VALUE)
    {
        error = GetLastError();
        free(file);
        return error;
    }
    ZipFile = file;
    file->InputBuffer = static_cast<char*>(malloc(INPUT_BUFFER_SIZE));

    LARGE_INTEGER size;
    if (!GetFileSizeEx(file->File, &size))
        return GetLastError();
    if (size.QuadPart == 0)
        return ERROR_BAD_FORMAT;
    file->Size = size.QuadPart;

    SetLastError(ERROR_SUCCESS);
    const int result = CheckZip();
    if (result == IDS_NODISPLAY)
    {
        error = GetLastError();
        return error ? error : ERROR_READ_FAULT;
    }
    if (result == IDS_ERRMULTIVOL || result == IDS_UNSUP_CD_ENCRYPTION)
        return ERROR_NOT_SUPPORTED;
    if (result == IDS_LOWMEM)
        return ERROR_NOT_ENOUGH_MEMORY;
    if (result || (!Zip64 && (EOCentrDir.DiskNum == 0xFFFF || EOCentrDir.StartDisk == 0xFFFF ||
                             EOCentrDir.CentrDirSize == 0xFFFFFFFF || EOCentrDir.CentrDirOffs == 0xFFFFFFFF)))
        return ERROR_BAD_FORMAT;
    if (CentralEntryCount > MAXDWORD)
        return ERROR_NOT_SUPPORTED;

    struct CentralHeaderBuffer
    {
        CFileHeader Header;
        char Tail[MAX_HEADER_SIZE - sizeof(CFileHeader)];
    };
    const std::unique_ptr<CentralHeaderBuffer> buffer(new CentralHeaderBuffer);
    if (!buffer)
        return ERROR_NOT_ENOUGH_MEMORY;
    QWORD offset = CentrDirOffs + ExtraBytes;
    const QWORD end = offset + CentrDirSize;
    DWORD index = 0;
    while (offset != end)
    {
        if (index >= CentralEntryCount || end - offset < sizeof(CFileHeader))
            return ERROR_BAD_FORMAT;
        CFileHeader& header = buffer->Header;
        const int headerResult = ReadCentralHeader(&header, &offset, NULL);
        if (headerResult == IDS_NODISPLAY)
            return GetLastError();
        if (headerResult || offset > end)
            return ERROR_BAD_FORMAT;

        std::wstring name;
        CFileInfo info;
        if (!ReadStoredNameW(header, name))
            return ERROR_NO_UNICODE_TRANSLATION;
        const DWORD attributes = header.ExternAttr;
        if (!ProcessHeader(&header, &info) || info.StartDisk != 0)
            return ERROR_BAD_FORMAT;

        SalamanderSdk::UnicodeArchiveMemberV1 member{};
        member.Size = sizeof(member);
        member.Index = index++;
        member.Path = name.c_str();
        member.UnpackedSize = info.Size;
        member.PackedSize = info.CompSize;
        member.PackedSizeDefined = TRUE;
        member.Attributes = attributes;
        member.AttributesDefined = TRUE;
        member.IsDirectory = info.IsDir || name.back() == L'/' || name.back() == L'\\';
        member.IsEncrypted = (header.Flag & GPF_ENCRYPTED) != 0;
        FILETIME localTime;
        member.LastWriteDefined = DosDateTimeToFileTime(header.Date, header.Time, &localTime) &&
                                  LocalFileTimeToFileTime(&localTime, &member.LastWrite);
        if (!sink(context, &member))
            return ERROR_CANCELLED;
    }
    return index == CentralEntryCount ? ERROR_SUCCESS : ERROR_BAD_FORMAT;
}

int CZipList::ListArchive(CSalamanderDirectoryAbstract* dir, BOOL& haveFiles)
{
    CALL_STACK_MESSAGE1("CZipList::ListArchive( )");
    int ret;

    haveFiles = FALSE;
    ret = CreateCFile(&ZipFile, ZipName, GENERIC_READ, FILE_SHARE_READ,
                      OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, PE_NOSKIP, NULL,
                      true, true); // set 'useReadCache' to TRUE -> optimized central directory reading
    if (ret)
        if (ret == ERR_LOWMEM)
            return ErrorID = IDS_LOWMEM;
        else
            return ErrorID = IDS_NODISPLAY;
    ErrorID = CheckZip();
    if (!ErrorID)
        return ErrorID = List(dir, haveFiles);
    return ErrorID;
}

int CZipList::List(CSalamanderDirectoryAbstract* dir, BOOL& haveFiles)
{
    CALL_STACK_MESSAGE1("CZipList::List()");
    CFileHeader* centralHeader;
    CFileInfo fileInfo;
    CFileData file;
    int errorID = 0;
    QWORD readOffset;
    //  char *              pathBuf;
    LPCTSTR path;
    LPTSTR name;

    if (ZeroZip)
        return 0;
    centralHeader = (CFileHeader*)malloc(MAX_HEADER_SIZE);
    fileInfo.Name = (LPTSTR)malloc(sizeof(TCHAR) * MAX_HEADER_SIZE);
    //  pathBuf = (char *) malloc( MAX_HEADER_SIZE);
    if (!centralHeader || !fileInfo.Name /* || !pathBuf*/)
    {
        if (centralHeader)
            free(centralHeader);
        //if (fileInfo.Name ) free(fileInfo.Name); freed in destructor
        //    if (pathBuf)
        //      free(pathBuf);
        return IDS_LOWMEM;
    }

START_LIST:
    // TRACE_I("zip listing started");

    haveFiles = FALSE;
    readOffset = CentrDirOffs + ExtraBytes;
    if (DiskNum != CentrDirStartDisk && MultiVol)
    {
        DiskNum = CentrDirStartDisk;
        errorID = ChangeDisk();
    }
    if (!errorID)
    {
        int sortByExtDirsAsFiles;
        int cnt = 0;

        SalamanderGeneral->GetConfigParameter(SALCFG_SORTBYEXTDIRSASFILES, &sortByExtDirsAsFiles,
                                              sizeof(sortByExtDirsAsFiles), NULL);

        QWORD readSize;
        for (readSize = 0; readSize < CentrDirSize; cnt++)
        {
            unsigned int s;
            int err = ReadCentralHeader(centralHeader, &readOffset, &s);
            if (err)
            {
                errorID = err;
                break;
            }
            readSize += s;
            if (centralHeader->Version >> 8 == HS_UNIX && !Unix)
            {
                Unix = TRUE;
                dir->Clear(NULL);
                dir->SetFlags(SALDIRFLAG_CASESENSITIVE);
                goto START_LIST;
            }
            int fileInfoNameLen = ProcessName(centralHeader, fileInfo.Name);
            if (fileInfoNameLen < 0)
            {
                errorID = IDS_ERRFORMAT;
                break;
            }
            ProcessHeader(centralHeader, &fileInfo);
            //      path = pathBuf;
            //      SplitPath(&path, &name, fileInfo.Name);
            // j.r. optimization instead of SplitPath
            path = fileInfo.Name;
            // _tcsrchr works correctly on MBCS file names
            name = _tcsrchr(fileInfo.Name, '\\');
            /*      name = fileInfo.Name + fileInfoNameLen;
      while (name > fileInfo.Name && *name != '\\')
        name--;*/
            if (name && (*name == '\\'))
            {
                *name = 0;
                name++;
            }
            else
            {
                name = fileInfo.Name;
                path = _T("");
            }
            int nameLen = (int)(fileInfo.Name + fileInfoNameLen - name);

            file.NameLen = nameLen;
            file.Name = (LPTSTR)SalamanderGeneral->Alloc(sizeof(TCHAR) * (file.NameLen + 1));
            if (!file.Name)
            {
                errorID = IDS_LOWMEM;
                break;
            }
            memcpy(file.Name, name, sizeof(TCHAR) * (file.NameLen + 1));
            //initialize remaining members of CFileData
            file.Size = CQuadWord().SetUI64(fileInfo.Size);
            file.Attr = fileInfo.FileAttr & FILE_ATTTRIBUTE_MASK;
            if (fileInfo.Flag & GPF_ENCRYPTED)
                file.Attr |= FILE_ATTRIBUTE_ENCRYPTED;
            file.LastWrite = fileInfo.LastWrite;
            file.DosName = NULL;
            file.Hidden = file.Attr & FILE_ATTRIBUTE_HIDDEN ? 1 : 0;
            file.PluginData = (DWORD_PTR) new CZIPFileData(fileInfo.CompSize, cnt, Unix);
            if (!file.PluginData)
            {
                SalamanderGeneral->Free(file.Name);
                errorID = IDS_LOWMEM;
                break;
            }

            if (!sortByExtDirsAsFiles && fileInfo.IsDir)
            {
                file.Ext = file.Name + file.NameLen; // directories do not have extensions
            }
            else
            {
                char* dot = file.Name + file.NameLen - 1;
                //search backward for last dot
                for (; dot >= file.Name && *dot != '.'; dot--)
                    ; // ".cvspass" is extension in Windows
                //dot found?
                if (dot >= file.Name)
                    file.Ext = dot + 1;
                else
                    file.Ext = file.Name + file.NameLen;
            }
            file.IsOffline = 0;
            if (fileInfo.IsDir)
            {
                file.IsLink = 0;
                if (!dir->AddDir(path, file, NULL))
                {
                    delete (CZIPFileData*)file.PluginData;
                    TRACE_E("Error adding directory " << path << "\\" << file.Name << " in the list");
                    SalamanderGeneral->Free(file.Name);
                    if (_tcslen(path) >= _MAX_PATH)
                    {
                        errorID = IDS_ERRADDDIR_TOOLONG;
                        // NOTE: no break! We continue parsing the archive
                    }
                    else
                    {
                        errorID = IDS_ERRADDDIR;
                        break;
                    }
                }
            }
            else
            {
                file.IsLink = SalamanderGeneral->IsFileLink(file.Ext);
                if (!dir->AddFile(path, file, NULL))
                {
                    delete (CZIPFileData*)file.PluginData;
                    TRACE_E("Error adding file " << path << "\\" << file.Name << " to the list");
                    SalamanderGeneral->Free(file.Name);
                    if (_tcslen(path) >= _MAX_PATH)
                    {
                        errorID = IDS_ERRADDFILE_TOOLONG;
                        // NOTE: no break! We continue parsing the archive
                    }
                    else
                    {
                        errorID = IDS_ERRADDFILE;
                        break;
                    }
                }
            }

            /*
      TRACE_I("Listing file: " << fileInfo.Name <<
              ", method: " << fileInfo.Method <<
              ", flag: " << fileInfo.Flag <<
              ", isdir: " << fileInfo.IsDir <<
              ", file attr: " << fileInfo.FileAttr);
*/
        }
        haveFiles = cnt > 0;
    }
    free(centralHeader);
    //free(fileInfo.Name); handled in the destructor
    //  free(pathBuf);

    // TRACE_I("zip listing finished");

    return errorID;
}

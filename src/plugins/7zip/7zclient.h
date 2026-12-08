// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

// ************************************************************************************************
//
// C7zClient
//
// 7za.dll library sandbox
//

#include "7za/CPP/Common/StringConvert.h"
#include "7za/CPP/7zip/Common/FileStreams.h"
#include "7za/CPP/7zip/Archive/IArchive.h"
#include "7za/CPP/Windows/PropVariant.h"
#include "7za/CPP/Windows/PropVariantConv.h"
#include "7za/CPP/Windows/DLL.h"
#include "7za/CPP/Windows/Defs.h"

#include "extract.h"
#include "update.h"

#include "structs.h"
#include "spl_unicode.h"

#ifndef FILE_ATTRIBUTE_UNIX_EXTENSION
// Transfered from p7zip (portable 7zip)
#define FILE_ATTRIBUTE_UNIX_EXTENSION 0x8000 /* trick for Unix */
#endif

#ifndef S_ISLNK
// Transfered from sys/stat.h on Mac (and other Unix systems)
#define S_ISLNK(m) (((m) & 0170000) == 0120000) /* symbolic link */
#endif

// three error states.
// there are situations where TRUE/FALSE is not enough. we have an operation that can encounter an error. sometimes we can
// and want to continue the operation, other times we cannot. if we can continue, we return OPER_CONTINUE,
// if continuing is not possible (out of memory, etc.) -> OPER_CANCEL. if everything is OK -> OPER_OK
#define OPER_OK 0
#define OPER_CONTINUE 1
#define OPER_CANCEL 2

#define E_STOPEXTRACTION (HRESULT)0x8000FEDC

#define MAX_PATH_LEN 1024

typedef UINT32(WINAPI* TCreateObjectFunc)(const GUID* clsID, const GUID* interfaceID, void** outObject);

// used to pass the items that will be extracted
struct CArchiveItemInfo
{
    CSysString NameInArchive; // in the archive (i.e. including the path)
    const CFileData* FileData;
    bool IsDir;

    CArchiveItemInfo(CSysString name, const CFileData* fd, bool isDir)
    {
        NameInArchive = name;
        FileData = fd;
        IsDir = isDir;
    }
};

// ************************************************************************************************
//
// C7zClient
//

namespace Salamander { class ArchiveMutationOriginal; }

class C7zClient : public NWindows::NDLL::CLibrary
{
public:
    struct CItemData
    {
        UINT32 Idx;
        BOOL Encrypted;
        UINT64 PackedSize;
        char* Method;
        UString OriginalPath; // owned exact UTF-16 archive member path, never an ACP alias
        BOOL LegacyPathExact; // TRUE only if the legacy representation round-trips exactly

        CItemData();
        ~CItemData();
        void SetMethod(const char* method);
    };

protected:
    // Only the optional W panel listing owns metadata here. The old
    // directory vtable still transfers each CItemData as before.
    std::vector<std::unique_ptr<CItemData>> WidePanelItems;
    BOOL CreateObject(const GUID* interfaceID, void** object);

public:
    C7zClient();
    ~C7zClient();

    // Legacy panel listing may warn and show the representable subset. A caller
    // that may delete the source archive must require a complete enumeration.
    BOOL ListArchive(const char* fileName, CSalamanderDirectoryAbstract* dir, CPluginDataInterface*& pluginData, UString& password,
                     BOOL requireComplete = FALSE, BOOL allowExtendedPanelPaths = FALSE);

    BOOL ListMembersW(const WCHAR* archivePath, SalamanderSdk::UnicodeArchiveMemberSinkV1 sink, void* context);
    BOOL ListPanelMembersW(const WCHAR* archivePath, SalamanderSdk::UnicodeArchivePanelMemberSinkV1 sink,
                           void* context, UString& password);
    BOOL ListPanelOrLegacy(const char* archivePath, CSalamanderDirectoryAbstract* dir,
                           SalamanderSdk::UnicodeArchivePanelMemberSinkV1 sink, void* context,
                           CPluginDataInterface*& pluginData, BOOL& useWide);
    BOOL ExtractFilesW(CSalamanderForOperationsAbstract* operations, const WCHAR* archivePath,
                       const SalamanderSdk::UnicodeArchiveMemberV1* expected, DWORD count,
                       const SalamanderSdk::UnicodeArchiveOutputV1* output);

    int Decompress(CSalamanderForOperationsAbstract* salamander, const char* archiveName, const char* outDir,
                   TIndirectArray<CArchiveItemInfo>* itemList, UString& password, BOOL silentDelete = FALSE);

    int TestArchive(CSalamanderForOperationsAbstract* salamander, const char* fileName);

    int Update(CSalamanderForOperationsAbstract* salamander, const char* archiveName, const char* srcPath, BOOL isNewArchive,
               TIndirectArray<CFileItem>* fileList, CCompressParams* compressParams, bool passwordIsDefined, UString password);

    int Delete(CSalamanderForOperationsAbstract* salamander, const char* archiveName,
               TIndirectArray<CArchiveItemInfo>* archiveList, bool passwordIsDefined, UString& password);

protected:
    BOOL ListOpenedLegacyArchive(IInArchive* inArchive, UINT32 numItems, const char* fileName,
                                 CSalamanderDirectoryAbstract* dir, CPluginDataInterface*& pluginData,
                                 BOOL requireComplete, BOOL allowExtendedPanelPaths);
    BOOL ListOpenedPanelW(IInArchive* archive, UINT32 count, const WCHAR* archiveName,
                          SalamanderSdk::UnicodeArchivePanelMemberSinkV1 sink, void* context);
    BOOL OpenArchive(const char* fileName, IInArchive** archive, UString& password, BOOL quiet = FALSE,
                     Salamander::ArchiveMutationOriginal* mutationOriginal = NULL);
    BOOL OpenArchiveW(const WCHAR* fileName, IInArchive** archive, UString& password);

    // A numeric member index from a previous listing is not a persistent identity.
    BOOL ValidateLegacySelection(IInArchive* archive, const char* archiveName,
                                 TIndirectArray<CArchiveItemInfo>* items);
    BOOL FillItemData(IInArchive* archive, UINT32 index, C7zClient::CItemData* itemData);
    BOOL AddFileDir(IInArchive* archive, UINT32 idx,
                    CSalamanderDirectoryAbstract* dir, CPluginDataInterface*& pluginData,
                    BOOL* reportTooLongPathErr, const char* archiveName, BOOL requireComplete,
                    bool& skippedLongPath);

    int GetArchiveItemList(IInArchive* archive, TIndirectArray<CArchiveItem>** archiveItems, UINT32* numItems);

    int UpdateMakeUpdateList(TIndirectArray<CFileItem>* fileList, TIndirectArray<CArchiveItem>* archiveItems,
                             TIndirectArray<CUpdateInfo>* updateList);
    int DeleteMakeUpdateList(TIndirectArray<CArchiveItem>* archiveItems, TIndirectArray<CArchiveItemInfo>* deleteList,
                             TIndirectArray<CUpdateInfo>* updateList);

    HRESULT SetCompressionParams(IOutArchive* outArchive, CCompressParams* compressParams);
};

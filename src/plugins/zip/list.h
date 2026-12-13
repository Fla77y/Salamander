// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "spl_unicode.h"
#include <vector>
#include <string_view>

class CSalamanderCryptAbstract;

class CZipList : public CZipCommon
{
    DWORD OpenWideArchive(const WCHAR* path);
    DWORD AdoptWideArchive(HANDLE owned);

public:
    using WideProgress = BOOL (*)(void*, int);
    struct WideExtractionMember
    {
        DWORD Index;
        QWORD HeaderOffset;
        QWORD DataOffset;
        QWORD RecordEnd; // includes any verified data descriptor
        QWORD PackedSize;
        QWORD UnpackedSize;
        DWORD Crc;
        unsigned Method;
        bool Encrypted;
        unsigned char PasswordCheck;
        unsigned AesVersion;
        unsigned AesStrength;
    };

private:
    DWORD PrepareWideExtractionImpl(const WCHAR* path,
        const SalamanderSdk::UnicodeArchiveMemberV1* expected, DWORD count,
        std::vector<WideExtractionMember>& output, WideProgress progress,
        void* progressContext, bool mutation);

public:
    // Rewrite validated ordinary single-volume records into an exclusively
    // owned stage. Consumes the source handle, borrows the writer. No publish.
    DWORD RewriteWideDeletion(HANDLE ownedSource, HANDLE writer,
        const SalamanderSdk::UnicodeArchiveMemberV1* snapshot, DWORD memberCount,
        const DWORD* selected, DWORD selectedCount, CSalamanderForOperationsAbstract* operations);

    // Keep the original local records and directory entries byte for byte,
    // appending one new leaf in an exclusively owned stage.
    DWORD RewriteWideAddition(HANDLE ownedArchive, HANDLE writer, HANDLE source, const WCHAR* member,
        int level, bool timeToNewest, CSalamanderForOperationsAbstract* operations);

    // Internal preflight. The retained ZipFile owns the source until this
    // object is destroyed; offsets must never be reused with another handle.
    DWORD PrepareWideExtraction(const WCHAR* path, const SalamanderSdk::UnicodeArchiveMemberV1* expected,
                                DWORD count, std::vector<WideExtractionMember>& output,
                                WideProgress progress = nullptr, void* progressContext = nullptr);
    DWORD TransferWideFiles(CSalamanderForOperationsAbstract* operations, const WCHAR* path,
                            const SalamanderSdk::UnicodeArchiveMemberV1* expected, DWORD count,
                            const SalamanderSdk::UnicodeArchiveOutputV1* output,
                            const std::string_view* password = nullptr);

    // Internal service boundary, shared by the host adapter and isolated SPL probe.
    DWORD TransferWideFilesWithServices(const WCHAR* path,
                                        const SalamanderSdk::UnicodeArchiveMemberV1* expected, DWORD count,
                                        const SalamanderSdk::UnicodeArchiveOutputV1* output,
                                        CSalamanderZLIBAbstract* library, WideProgress progress, void* progressContext,
                                        const std::string_view* password = nullptr, CSalamanderCryptAbstract* cryptLibrary = nullptr);

    CZipList(const char* zipName, CSalamanderForOperationsAbstract* salamander) : CZipCommon(zipName, "", salamander, NULL)
    {
        Extract = true;
    }
    CZipList() : CZipCommon("", "", NULL, NULL, true)
    {
        Extract = false;
    }
    using WideNativeMemberSink = BOOL (*)(void*, const SalamanderSdk::UnicodeArchiveMemberV1*,
                                          DWORD attributes, const FILETIME&, BOOL unix);
    DWORD ListMembersW(const WCHAR* path, SalamanderSdk::UnicodeArchiveMemberSinkV1 sink, void* context,
                       WideNativeMemberSink nativeSink = nullptr, bool* opened = nullptr);
    DWORD VisitOpenedWideMembers(SalamanderSdk::UnicodeArchiveMemberSinkV1 sink, void* context,
                                 WideNativeMemberSink nativeSink = nullptr);
    int ListArchive(CSalamanderDirectoryAbstract* dir, BOOL& haveFiles);
    int List(CSalamanderDirectoryAbstract* dir, BOOL& haveFiles);
};

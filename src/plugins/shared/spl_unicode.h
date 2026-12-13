// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <windows.h>

// Optional, independent extension of SDK 103. No legacy vtable or layout is
// extended. A plugin implementing this contract exports the exact undecorated
// name SalamanderPluginQueryUnicodeViewer (use a .def file on x86 as well).
// Older hosts ignore the export; older plugins need not export it.
struct CSalamanderPluginViewerData;
class CSalamanderForOperationsAbstract;
struct CFileData;
class CPluginDataInterfaceAbstract;
class CSalamanderDirectoryAbstract;

namespace SalamanderSdk
{
constexpr DWORD UnicodeViewerVersion1 = 1;
constexpr char UnicodeViewerExportName[] = "SalamanderPluginQueryUnicodeViewer";

#pragma pack(push, 4)
struct UnicodeViewerV1
{
    DWORD Size;
    DWORD Version;
    // name: exact, null-terminated UTF-16 identity, valid for the call.
    // No ACP conversion or MAX_PATH truncation is permitted. The callee must
    // copy the name if it outlives the call. Window, lock and enumeration
    // semantics are those of spl_view.h; caller owns the table storage.
    // Optional diagnostic on FALSE: SetLastError may carry a raw Win32
    // error or HRESULT. It is advisory only; zero or an absent diagnostic
    // must not change viewer selection or the meaning of the BOOL result.
    BOOL (WINAPI* CanViewFileW)(const WCHAR* name);
    BOOL (WINAPI* ViewFileW)(const WCHAR* name, int left, int top,
                             int width, int height, UINT showCmd,
                             BOOL alwaysOnTop, BOOL returnLock, HANDLE* lock,
                             BOOL* lockOwner, CSalamanderPluginViewerData* viewerData,
                             int enumFilesSourceUID, int enumFilesCurrentIndex);
};
#pragma pack(pop)

// Query must not write beyond capacity. Return FALSE for unsupported versions.
// On success set Size to sizeof(UnicodeViewerV1), Version to the requested
// version and both callbacks. The host calls only while the module is loaded.
using QueryUnicodeViewer = BOOL (WINAPI*)(DWORD version, DWORD capacity,
                                          UnicodeViewerV1* output);

inline bool NegotiateUnicodeViewerV1(QueryUnicodeViewer query, UnicodeViewerV1& output)
{
    output = {};
    if (!query)
        return false;
    UnicodeViewerV1 candidate{};
    if (!query(UnicodeViewerVersion1, static_cast<DWORD>(sizeof(candidate)), &candidate) ||
        candidate.Size != sizeof(candidate) ||
        candidate.Version != UnicodeViewerVersion1 ||
        !candidate.CanViewFileW || !candidate.ViewFileW)
        return false;
    output = candidate;
    return true;
}

// V2 adds a host-owned navigation service to the W viewer call. A V2
// plugin must also negotiate V1 (including the existing capability probe).
// The callback/context may be copied, not the borrowed services table.
// Valid until the plugin's viewers have closed, before unloading the module.
// Call from a viewer thread, never the main host thread. Names are exact
// extended-length absolute paths; buffer capacity is in WCHARs including NUL.
// index and result are committed only on success. Use index=-1 for first/last.
// No ownership or C++ exceptions cross the ABI.
constexpr DWORD UnicodeViewerVersion2 = 2;
constexpr DWORD UnicodeViewerPathCapacity = 32768;
using UnicodeViewerNavigateW = BOOL (WINAPI*)(void* context, int sourceUID,
    int* index, const WCHAR* current, BOOL previous, BOOL onlySelected,
    WCHAR* result, DWORD capacity);

#pragma pack(push, 4)
struct UnicodeViewerServicesV2
{
    DWORD Size;
    void* Context;
    UnicodeViewerNavigateW NavigateW;
};
struct UnicodeViewerV2
{
    DWORD Size;
    DWORD Version;
    BOOL (WINAPI* CanViewFileW)(const WCHAR* name);
    BOOL (WINAPI* ViewFileW)(const WCHAR* name, int left, int top,
        int width, int height, UINT showCmd, BOOL alwaysOnTop, BOOL returnLock,
        HANDLE* lock, BOOL* lockOwner, CSalamanderPluginViewerData* viewerData,
        int enumFilesSourceUID, int enumFilesCurrentIndex,
        const UnicodeViewerServicesV2* services);
};
#pragma pack(pop)

inline bool NegotiateUnicodeViewerV2(QueryUnicodeViewer query, UnicodeViewerV2& output)
{
    output = {};
    if (!query)
        return false;
    UnicodeViewerV2 candidate{};
    if (!query(UnicodeViewerVersion2, static_cast<DWORD>(sizeof(candidate)),
               reinterpret_cast<UnicodeViewerV1*>(&candidate)) ||
        candidate.Size != sizeof(candidate) || candidate.Version != UnicodeViewerVersion2 ||
        !candidate.CanViewFileW || !candidate.ViewFileW)
        return false;
    output = candidate;
    return true;
}

// V3 retains the V2 viewer table layout and extends only the borrowed
// services table. V2.Size identifies its complete containing V3 table.
// A V3 implementation also negotiates V1 and V2 for older hosts.
// ToggleSelectionW is atomic at the source: a stale/missing identity must
// never mutate another row. The index is updated only on success.
constexpr DWORD UnicodeViewerVersion3 = 3;
using UnicodeViewerToggleSelectionW = BOOL (WINAPI*)(void* context,
    int sourceUID, int* index, const WCHAR* current);

#pragma pack(push, 4)
struct UnicodeViewerServicesV3
{
    UnicodeViewerServicesV2 V2;
    UnicodeViewerToggleSelectionW ToggleSelectionW;
};
#pragma pack(pop)

inline bool NegotiateUnicodeViewerV3(QueryUnicodeViewer query, UnicodeViewerV2& output)
{
    output = {};
    if (!query)
        return false;
    UnicodeViewerV2 candidate{};
    if (!query(UnicodeViewerVersion3, static_cast<DWORD>(sizeof(candidate)),
               reinterpret_cast<UnicodeViewerV1*>(&candidate)) ||
        candidate.Size != sizeof(candidate) || candidate.Version != UnicodeViewerVersion3 ||
        !candidate.CanViewFileW || !candidate.ViewFileW)
        return false;
    output = candidate;
    return true;
}

// V4 adds a read-only selection query to the V3 services prefix. Like V3,
// the viewer table remains V2-sized; the service size discriminates layouts.
// Call on a viewer thread. On failure neither index nor selected is modified.
constexpr DWORD UnicodeViewerVersion4 = 4;
using UnicodeViewerQuerySelectionW = BOOL (WINAPI*)(void* context,
    int sourceUID, int* index, const WCHAR* current, BOOL* selected);

#pragma pack(push, 4)
struct UnicodeViewerServicesV4
{
    UnicodeViewerServicesV3 V3;
    UnicodeViewerQuerySelectionW QuerySelectionW;
};
#pragma pack(pop)

inline bool NegotiateUnicodeViewerV4(QueryUnicodeViewer query, UnicodeViewerV2& output)
{
    output = {};
    if (!query)
        return false;
    UnicodeViewerV2 candidate{};
    if (!query(UnicodeViewerVersion4, static_cast<DWORD>(sizeof(candidate)),
               reinterpret_cast<UnicodeViewerV1*>(&candidate)) ||
        candidate.Size != sizeof(candidate) || candidate.Version != UnicodeViewerVersion4 ||
        !candidate.CanViewFileW || !candidate.ViewFileW)
        return false;
    output = candidate;
    return true;
}

// V5 adds a non-mutating navigation availability probe. The host resolves
// the same associated W-file candidate as NavigateW but does not publish
// a path or change the caller's index. Busy permits retry; End is a known
// list boundary, and Unavailable indicates no usable source/contract.
constexpr DWORD UnicodeViewerVersion5 = 5;
enum class UnicodeViewerProbeResult : DWORD
{
    Unavailable = 0, Found = 1, End = 2, Busy = 3
};
using UnicodeViewerProbeW = UnicodeViewerProbeResult (WINAPI*)(
    void* context, int sourceUID, int index, const WCHAR* current,
    BOOL previous, BOOL onlySelected);

#pragma pack(push, 4)
struct UnicodeViewerServicesV5
{
    UnicodeViewerServicesV4 V4;
    UnicodeViewerProbeW ProbeW;
};
#pragma pack(pop)

inline bool NegotiateUnicodeViewerV5(QueryUnicodeViewer query, UnicodeViewerV2& output)
{
    output = {};
    if (!query)
        return false;
    UnicodeViewerV2 candidate{};
    if (!query(UnicodeViewerVersion5, static_cast<DWORD>(sizeof(candidate)),
               reinterpret_cast<UnicodeViewerV1*>(&candidate)) ||
        candidate.Size != sizeof(candidate) || candidate.Version != UnicodeViewerVersion5 ||
        !candidate.CanViewFileW || !candidate.ViewFileW)
        return false;
    output = candidate;
    return true;
}

// Optional menu extension, independent of both SDK 103 and UnicodeViewerV1.
// The plugin must only advertise commands that can consume the complete W
// selection without subsequently retrieving filenames through the legacy ABI.
constexpr DWORD UnicodeMenuVersion1 = 1;
constexpr char UnicodeMenuExportName[] = "SalamanderPluginQueryUnicodeMenu";

#pragma pack(push, 4)
struct UnicodeMenuItemV1
{
    const WCHAR* Name; // exact leaf name, not an ACP alias
    BOOL IsDirectory;
};

struct UnicodeMenuSelectionV1
{
    DWORD Size;
    const WCHAR* Root; // exact absolute disk directory, no MAX_PATH limit
    DWORD Count;
    const UnicodeMenuItemV1* Items;
};

struct UnicodeMenuV1
{
    DWORD Size;
    DWORD Version;
    BOOL (WINAPI* CanExecuteMenuItemW)(int id);
    // Return value has the same selection-clearing semantics as the legacy
    // ExecuteMenuItem. Root, Items and every Name are borrowed for this
    // synchronous call only. Copy all needed values before starting a thread.
    // The plugin owns filesystem validation and user-visible error handling.
    // No exceptions or ownership of allocations may cross the ABI.
    BOOL (WINAPI* ExecuteMenuItemW)(HWND parent, int id, DWORD eventMask,
                                   const UnicodeMenuSelectionV1* selection);
};
#pragma pack(pop)

using QueryUnicodeMenu = BOOL (WINAPI*)(DWORD version, DWORD capacity,
                                        UnicodeMenuV1* output);

inline bool NegotiateUnicodeMenuV1(QueryUnicodeMenu query, UnicodeMenuV1& output)
{
    output = {};
    if (!query)
        return false;
    UnicodeMenuV1 candidate{};
    if (!query(UnicodeMenuVersion1, static_cast<DWORD>(sizeof(candidate)), &candidate) ||
        candidate.Size != sizeof(candidate) ||
        candidate.Version != UnicodeMenuVersion1 ||
        !candidate.CanExecuteMenuItemW || !candidate.ExecuteMenuItemW)
        return false;
    output = candidate;
    return true;
}

// Version 2 leaves every V1 layout intact and supplies the original host
// file-error/overwrite/question dialogs with exact UTF-16 path statics.
// Service function pointers are valid until host shutdown, including while a
// plugin-owned dialog thread is alive. All text arguments are call-borrowed;
// localized descriptions retain the existing SDK language encoding.
constexpr DWORD UnicodeMenuVersion2 = 2;
#pragma pack(push, 4)
struct UnicodeMenuServicesV2
{
    DWORD Size;
    int (WINAPI* DialogErrorW)(HWND, DWORD, const WCHAR*, const char*, const char*);
    int (WINAPI* DialogOverwriteW)(HWND, DWORD, const WCHAR*, const char*, const WCHAR*, const char*);
    int (WINAPI* DialogQuestionW)(HWND, DWORD, const WCHAR*, const char*, const char*);
    int (WINAPI* CompareNamesW)(const WCHAR*, DWORD, const WCHAR*, DWORD, BOOL);
};
struct UnicodeMenuSelectionV2
{
    UnicodeMenuSelectionV1 Selection;
    const UnicodeMenuServicesV2* Services;
};
struct UnicodeMenuV2
{
    DWORD Size;
    DWORD Version;
    BOOL (WINAPI* CanExecuteMenuItemW)(int id);
    BOOL (WINAPI* ExecuteMenuItemW)(HWND, int, DWORD, const UnicodeMenuSelectionV2*);
};
#pragma pack(pop)
using QueryUnicodeMenuV2 = BOOL (WINAPI*)(DWORD, DWORD, UnicodeMenuV2*);
inline bool NegotiateUnicodeMenuV2(QueryUnicodeMenuV2 query, UnicodeMenuV2& output)
{
    output = {};
    if (!query)
        return false;
    UnicodeMenuV2 candidate{};
    if (!query(UnicodeMenuVersion2, static_cast<DWORD>(sizeof(candidate)), &candidate) ||
        candidate.Size != sizeof(candidate) || candidate.Version != UnicodeMenuVersion2 ||
        !candidate.CanExecuteMenuItemW || !candidate.ExecuteMenuItemW)
        return false;
    output = candidate;
    return true;
}
// Optional read-only archive listing extension. It is not a capability
// declaration for extraction, mutation or the legacy directory vtable.
constexpr DWORD UnicodeArchiveListingVersion1 = 1;
constexpr char UnicodeArchiveListingExportName[] = "SalamanderPluginQueryUnicodeArchiveListing";

#pragma pack(push, 4)
struct UnicodeArchiveMemberV1
{
    DWORD Size;
    DWORD Index; // index in this enumeration only; not a persistent identity
    const WCHAR* Path; // exact member path, no ACP conversion or truncation
    ULONGLONG UnpackedSize;
    ULONGLONG PackedSize;
    FILETIME LastWrite;
    DWORD Attributes; // original archive attributes, including format-specific bits
    BOOL IsDirectory;
    BOOL IsEncrypted;
    BOOL IsAnti;
    BOOL PackedSizeDefined;
    BOOL LastWriteDefined;
    BOOL AttributesDefined;
};
using UnicodeArchiveMemberSinkV1 = BOOL (WINAPI*)(void*, const UnicodeArchiveMemberV1*);
struct UnicodeArchiveListingV1
{
    DWORD Size;
    DWORD Version;
    // Called on the main thread after plugin initialization. ArchivePath
    // is an exact absolute disk path. Implementations may refuse unsupported
    // disk paths rather than convert them lossily. Path and member are borrowed
    // only during the callback; the receiver must copy anything it retains.
    // FALSE from the sink aborts the enumeration. On ANY FALSE result the
    // receiver must discard its entire provisional listing. TRUE means every
    // archive index was delivered. No ownership or exceptions cross the ABI.
    BOOL (WINAPI* ListMembersW)(const WCHAR* archivePath,
                                 UnicodeArchiveMemberSinkV1 sink, void* context);
};
#pragma pack(pop)

using QueryUnicodeArchiveListing = BOOL (WINAPI*)(DWORD, DWORD, UnicodeArchiveListingV1*);
inline bool NegotiateUnicodeArchiveListingV1(QueryUnicodeArchiveListing query,
                                             UnicodeArchiveListingV1& output)
{
    output = {};
    if (!query)
        return false;
    UnicodeArchiveListingV1 candidate{};
    if (!query(UnicodeArchiveListingVersion1, static_cast<DWORD>(sizeof(candidate)), &candidate) ||
        candidate.Size != sizeof(candidate) ||
        candidate.Version != UnicodeArchiveListingVersion1 ||
        !candidate.ListMembersW)
        return false;
    output = candidate;
    return true;
}

// Optional extraction transport, independent of the listing extension and
// SDK-103 vtables. The host owns the destination plan, file handles,
// overwrite decisions, directory creation, metadata and failure cleanup.
// The plugin only emits the selected file bytes. All arguments are borrowed
// until the synchronous call returns; callbacks can run on decoder threads.
// Callbacks must not throw, retain pointers, or call main-thread-only APIs
// directly. S_OK means all bytes accepted; any other result aborts.
// CompleteMember is called only after the decoder reports success and the
// exact expected byte count has been accepted (also for empty files).
// FALSE from ExtractFilesW means the host must not claim batch success.
constexpr DWORD UnicodeArchiveExtractionVersion1 = 1;
constexpr char UnicodeArchiveExtractionExportName[] = "SalamanderPluginQueryUnicodeArchiveExtraction";

#pragma pack(push, 4)
struct UnicodeArchiveOutputV1
{
    DWORD Size;
    void* Context;
    HRESULT (WINAPI* WriteMember)(void* context, DWORD index, const void* data, DWORD size);
    HRESULT (WINAPI* CompleteMember)(void* context, DWORD index);
};
struct UnicodeArchiveExtractionV1
{
    DWORD Size;
    DWORD Version;
    // The existing host progress dialog must already be open. Expected
    // records contain original W paths and metadata, not destination names.
    // Only file records are accepted. The caller handles directory entries.
    // Duplicate indices, stale records, anti-items and links are rejected
    // before any output callback is invoked. No ANSI fallback.
    BOOL (WINAPI* ExtractFilesW)(CSalamanderForOperationsAbstract* operations,
                                 const WCHAR* archivePath,
                                 const UnicodeArchiveMemberV1* expected, DWORD count,
                                 const UnicodeArchiveOutputV1* output);
};
#pragma pack(pop)
using QueryUnicodeArchiveExtraction = BOOL (WINAPI*)(DWORD, DWORD, UnicodeArchiveExtractionV1*);
inline bool NegotiateUnicodeArchiveExtractionV1(QueryUnicodeArchiveExtraction query,
                                                UnicodeArchiveExtractionV1& output)
{
    output = {};
    if (!query)
        return false;
    UnicodeArchiveExtractionV1 candidate{};
    if (!query(UnicodeArchiveExtractionVersion1, static_cast<DWORD>(sizeof(candidate)), &candidate) ||
        candidate.Size != sizeof(candidate) ||
        candidate.Version != UnicodeArchiveExtractionVersion1 ||
        !candidate.ExtractFilesW)
        return false;
    output = candidate;
    return true;
}

// Optional new-archive creation. The host resolves the selected native
// disk row, opens its ordinary file with read-only sharing and retains the
// handle across this synchronous call. The plugin borrows (never closes)
// that handle, and may seek/read it. memberName is an exact UTF-16 leaf,
// archivePath a validated absolute UTF-16 disk path. Never overwrite an
// existing archive or remove the source. FALSE is not commit success.
constexpr DWORD UnicodeArchiveCreationVersion1 = 1;
constexpr char UnicodeArchiveCreationExportName[] = "SalamanderPluginQueryUnicodeArchiveCreation";
#pragma pack(push, 4)
struct UnicodeArchiveCreationV1
{
    DWORD Size;
    DWORD Version;
    BOOL (WINAPI* CreateArchiveW)(CSalamanderForOperationsAbstract* operations,
        const WCHAR* archivePath, HANDLE source, const WCHAR* memberName);
};
#pragma pack(pop)
using QueryUnicodeArchiveCreation = BOOL (WINAPI*)(DWORD, DWORD, UnicodeArchiveCreationV1*);
inline bool NegotiateUnicodeArchiveCreationV1(QueryUnicodeArchiveCreation query,
                                               UnicodeArchiveCreationV1& output)
{
    output = {};
    if (!query)
        return false;
    UnicodeArchiveCreationV1 candidate{};
    if (!query(UnicodeArchiveCreationVersion1, static_cast<DWORD>(sizeof(candidate)), &candidate) ||
        candidate.Size != sizeof(candidate) || candidate.Version != UnicodeArchiveCreationVersion1 ||
        !candidate.CreateArchiveW)
        return false;
    output = candidate;
    return true;
}

// Updates an already existing ordinary archive, using the identity captured
// by the host before the user chose Add or Overwrite. All inputs are borrowed.
// Append must refuse a duplicate member. Overwrite replaces the entire file
// transactionally. This table never creates an archive at a missing path.
constexpr DWORD UnicodeArchiveUpdateVersion1 = 1;
constexpr char UnicodeArchiveUpdateExportName[] = "SalamanderPluginQueryUnicodeArchiveUpdate";
#pragma pack(push, 4)
struct UnicodeArchiveUpdateV1
{
    DWORD Size;
    DWORD Version;
    BOOL (WINAPI* UpdateArchiveW)(CSalamanderForOperationsAbstract*, const WCHAR* archivePath,
        HANDLE source, const WCHAR* memberName, const BY_HANDLE_FILE_INFORMATION* expectedArchive,
        BOOL overwriteArchive);
};
#pragma pack(pop)
using QueryUnicodeArchiveUpdate = BOOL (WINAPI*)(DWORD, DWORD, UnicodeArchiveUpdateV1*);
inline bool NegotiateUnicodeArchiveUpdateV1(QueryUnicodeArchiveUpdate query,
                                             UnicodeArchiveUpdateV1& output)
{
    output = {};
    if (!query)
        return false;
    UnicodeArchiveUpdateV1 candidate{};
    if (!query(UnicodeArchiveUpdateVersion1, static_cast<DWORD>(sizeof(candidate)), &candidate) ||
        candidate.Size != sizeof(candidate) || candidate.Version != UnicodeArchiveUpdateVersion1 ||
        !candidate.UpdateArchiveW)
        return false;
    output = candidate;
    return true;
}

// Optional W mutation contract, independent of all legacy vtables.
// The host supplies the complete live panel snapshot and exact selected
// indices, with the original plugin-owned panel interface. The plugin must
// reject stale identity before publishing anything. All pointers are borrowed
// for this synchronous main-thread operation. FALSE is never a commit success.
constexpr DWORD UnicodeArchiveDeletionVersion1 = 1;
constexpr char UnicodeArchiveDeletionExportName[] = "SalamanderPluginQueryUnicodeArchiveDeletion";
#pragma pack(push, 4)
struct UnicodeArchiveDeletionV1
{
    DWORD Size;
    DWORD Version;
    BOOL (WINAPI* DeleteMembersW)(CSalamanderForOperationsAbstract* operations,
        const WCHAR* archivePath, CPluginDataInterfaceAbstract* panelData,
        const UnicodeArchiveMemberV1* snapshot, DWORD memberCount,
        const DWORD* selected, DWORD selectedCount);
};
#pragma pack(pop)
using QueryUnicodeArchiveDeletion = BOOL (WINAPI*)(DWORD, DWORD, UnicodeArchiveDeletionV1*);
inline bool NegotiateUnicodeArchiveDeletionV1(QueryUnicodeArchiveDeletion query,
                                               UnicodeArchiveDeletionV1& output)
{
    output = {};
    if (!query)
        return false;
    UnicodeArchiveDeletionV1 candidate{};
    if (!query(UnicodeArchiveDeletionVersion1, static_cast<DWORD>(sizeof(candidate)), &candidate) ||
        candidate.Size != sizeof(candidate) || candidate.Version != UnicodeArchiveDeletionVersion1 ||
        !candidate.DeleteMembersW)
        return false;
    output = candidate;
    return true;
}

// Optional panel listing with exact W identities AND the native column data
// from the SAME open archive handler. This is separate from the SDK-103
// directory vtable and from the read-only member listing V1.
constexpr DWORD UnicodeArchivePanelListingVersion1 = 1;
constexpr char UnicodeArchivePanelListingExportName[] = "SalamanderPluginQueryUnicodeArchivePanelListing";

#pragma pack(push, 4)
// member and row are call-borrowed. Name, Ext, DosName and NameLen in row
// MUST be null/zero: the host supplies presentation data from member.Path.
// The opaque PluginData and all referenced plugin-owned state stay valid
// until the successfully returned interface is released. The interface
// MUST return FALSE from CallReleaseForFiles/Dirs and own its row metadata.
// There is no per-row allocation ownership transfer to the host.
using UnicodeArchivePanelMemberSinkV1 = BOOL (WINAPI*)(void*, const UnicodeArchiveMemberV1*, const CFileData*);
struct UnicodeArchivePanelListingV1
{
    DWORD Size;
    DWORD Version;
    // Main-thread synchronous call. On success *pluginData is nonnull and
    // owned by the caller under the usual ReleasePluginDataInterface rule.
    // On ANY FALSE (including a rejected sink call), *pluginData is null;
    // the plugin destroys all provisional native data. The host discards
    // all provisional members/row copies. No legacy ANSI name is supplied.
    BOOL (WINAPI* ListPanelW)(const WCHAR*, UnicodeArchivePanelMemberSinkV1,
                              void*, CPluginDataInterfaceAbstract** pluginData);
};
#pragma pack(pop)
using QueryUnicodeArchivePanelListing = BOOL (WINAPI*)(DWORD, DWORD, UnicodeArchivePanelListingV1*);
inline bool NegotiateUnicodeArchivePanelListingV1(QueryUnicodeArchivePanelListing query,
                                                  UnicodeArchivePanelListingV1& output)
{
    output = {};
    if (!query)
        return false;
    UnicodeArchivePanelListingV1 candidate{};
    if (!query(UnicodeArchivePanelListingVersion1, static_cast<DWORD>(sizeof(candidate)), &candidate) ||
        candidate.Size != sizeof(candidate) ||
        candidate.Version != UnicodeArchivePanelListingVersion1 ||
        !candidate.ListPanelW)
        return false;
    output = candidate;
    return true;
}

// V2 negotiates the ordinary legacy listing or the W panel listing from
// ONE opened archive. V1 remains unchanged. This avoids duplicate password
// dialogs and preserves the existing listing for representable archives.
// The legacy physical archive name has the original SDK contract.
constexpr DWORD UnicodeArchivePanelListingVersion2 = 2;
#pragma pack(push, 4)
struct UnicodeArchivePanelListingV2
{
    DWORD Size;
    DWORD Version;
    // On success useWide selects exactly one output: the legacy directory
    // OR the W sink. The caller owns the returned interface on success.
    // On failure the directory is empty and *pluginData is null.
    BOOL (WINAPI* ListPanelOrLegacy)(const char* archivePath,
                                    CSalamanderDirectoryAbstract* legacyDir,
                                    UnicodeArchivePanelMemberSinkV1 sink,
                                    void* context, BOOL* useWide,
                                    CPluginDataInterfaceAbstract** pluginData);
};
#pragma pack(pop)
using QueryUnicodeArchivePanelListingV2 = QueryUnicodeArchivePanelListing;
inline bool NegotiateUnicodeArchivePanelListingV2(QueryUnicodeArchivePanelListingV2 query,
                                                  UnicodeArchivePanelListingV2& output)
{
    output = {};
    if (!query)
        return false;
    UnicodeArchivePanelListingV2 candidate{};
    if (!query(UnicodeArchivePanelListingVersion2, static_cast<DWORD>(sizeof(candidate)),
               reinterpret_cast<UnicodeArchivePanelListingV1*>(&candidate)) ||
        candidate.Size != sizeof(candidate) ||
        candidate.Version != UnicodeArchivePanelListingVersion2 ||
        !candidate.ListPanelOrLegacy)
        return false;
    output = candidate;
    return true;
}

// V3 is a read-only selection contract. A plugin that cannot preserve its
// legacy listing through V2 can explicitly decline BEFORE publishing any
// row or interface. The host then invokes the original SDK-103 listing.
// No fallback is allowed after a failed enumeration or a published row.
constexpr DWORD UnicodeArchivePanelListingVersion3 = 3;
#pragma pack(push, 4)
struct UnicodeArchivePanelListingV3
{
    DWORD Size;
    DWORD Version;
    BOOL (WINAPI* ListPanelIfRequiredW)(const WCHAR*, UnicodeArchivePanelMemberSinkV1,
                                       void*, BOOL* useWide, CPluginDataInterfaceAbstract** pluginData);
};
#pragma pack(pop)
inline bool NegotiateUnicodeArchivePanelListingV3(QueryUnicodeArchivePanelListing query,
                                                  UnicodeArchivePanelListingV3& output)
{
    output = {};
    if (!query)
        return false;
    UnicodeArchivePanelListingV3 candidate{};
    if (!query(UnicodeArchivePanelListingVersion3, static_cast<DWORD>(sizeof(candidate)),
               reinterpret_cast<UnicodeArchivePanelListingV1*>(&candidate)) ||
        candidate.Size != sizeof(candidate) ||
        candidate.Version != UnicodeArchivePanelListingVersion3 ||
        !candidate.ListPanelIfRequiredW)
        return false;
    output = candidate;
    return true;
}

} // namespace SalamanderSdk

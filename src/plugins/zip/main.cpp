// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
// CommentsTranslationProject: TRANSLATED

#include "precomp.h"
#include <tchar.h>
#include <crtdbg.h>
#include <ostream>
#include <commctrl.h>
#include <stdio.h>
#include <memory>
#include <vector>
#include <algorithm>
#include <climits>
#include "zip_utf8.h"
#include "../../common/utf16_disk_path.h"
// Reuse the already hardened handle-based archive transaction, including
// metadata, named streams, security and persistent recovery records.
#pragma push_macro("new")
#undef new
#include "../7zip/mutation_original.h"
#pragma pop_macro("new")

#include "versinfo.rh2"

#include "spl_com.h"
#include "spl_base.h"
#include "spl_gen.h"
#include "spl_arc.h"
#include "spl_menu.h"
#include "spl_vers.h"
#include "dbg.h"

#include "array2.h"

#include "selfextr/comdefs.h"
#include "config.h"
#include "typecons.h"
#include "chicon.h"
#include "common.h"
#include "list.h"
#include "extract.h"
#include "add_del.h"
#include "zipdll.h"
#include "dialogs.h"
#include "main.h"
#include "zip.rh"
#include "zip.rh2"
#include "lang\lang.rh"

static BOOL WINAPI ListZipMembersW(const WCHAR* archivePath, SalamanderSdk::UnicodeArchiveMemberSinkV1 sink,
                                   void* context)
{
    DWORD error;
    try
    {
        CZipList zip;
        error = zip.ListMembersW(archivePath, sink, context);
    }
    catch (const std::bad_alloc&)
    {
        error = ERROR_NOT_ENOUGH_MEMORY;
    }
    catch (...)
    {
        error = ERROR_INVALID_DATA;
    }
    SetLastError(error);
    return error == ERROR_SUCCESS;
}

extern "C" BOOL WINAPI SalamanderPluginQueryUnicodeArchiveListing(
    DWORD version, DWORD capacity, SalamanderSdk::UnicodeArchiveListingV1* output)
{
    if (!output || version != SalamanderSdk::UnicodeArchiveListingVersion1 ||
        capacity < sizeof(SalamanderSdk::UnicodeArchiveListingV1))
        return FALSE;
    *output = {static_cast<DWORD>(sizeof(*output)), version, ListZipMembersW};
    return TRUE;
}

#ifdef OPENSAL_ZIP_WIDE_PROBE
// Not a production SDK capability. This export exists only in the isolated
// probe build and exercises the same service boundary as the host adapter.
extern "C" __declspec(dllexport) DWORD WINAPI OpenSalZipWideExtractionProbeV1(
    const WCHAR* path, const SalamanderSdk::UnicodeArchiveMemberV1* expected, DWORD count,
    const SalamanderSdk::UnicodeArchiveOutputV1* output, CSalamanderZLIBAbstract* library,
    CZipList::WideProgress progress, void* progressContext)
{
    try
    {
        CZipList zip;
        return zip.TransferWideFilesWithServices(path, expected, count, output, library, progress, progressContext);
    }
    catch (const std::bad_alloc&) { return ERROR_NOT_ENOUGH_MEMORY; }
    catch (...) { return ERROR_INVALID_DATA; }
}
// Separate probe ABI keeps the original unencrypted probe unchanged.
extern "C" __declspec(dllexport) DWORD WINAPI OpenSalZipWideExtractionPasswordProbeV1(
    const WCHAR* path, const SalamanderSdk::UnicodeArchiveMemberV1* expected, DWORD count,
    const SalamanderSdk::UnicodeArchiveOutputV1* output, CSalamanderZLIBAbstract* library,
    CZipList::WideProgress progress, void* progressContext, const char* bytes, DWORD length)
{
    if ((!bytes && length) || length > 4096)
        return ERROR_INVALID_PARAMETER;
    try
    {
        const std::string_view password(bytes ? bytes : "", length);
        CZipList zip;
        return zip.TransferWideFilesWithServices(path, expected, count, output, library, progress, progressContext,
                                                 bytes ? &password : nullptr);
    }
    catch (const std::bad_alloc&) { return ERROR_NOT_ENOUGH_MEMORY; }
    catch (...) { return ERROR_INVALID_DATA; }
}
extern "C" __declspec(dllexport) DWORD WINAPI OpenSalZipWideExtractionAesProbeV1(
    const WCHAR* path, const SalamanderSdk::UnicodeArchiveMemberV1* expected, DWORD count,
    const SalamanderSdk::UnicodeArchiveOutputV1* output, CSalamanderZLIBAbstract* library,
    CZipList::WideProgress progress, void* progressContext, const char* bytes, DWORD length,
    CSalamanderCryptAbstract* cryptLibrary)
{
    if ((!bytes && length) || length > 4096)
        return ERROR_INVALID_PARAMETER;
    try
    {
        const std::string_view password(bytes ? bytes : "", length);
        CZipList zip;
        return zip.TransferWideFilesWithServices(path, expected, count, output, library, progress, progressContext,
                                                 bytes ? &password : nullptr, cryptLibrary);
    }
    catch (const std::bad_alloc&) { return ERROR_NOT_ENOUGH_MEMORY; }
    catch (...) { return ERROR_INVALID_DATA; }
}
#endif

namespace
{
struct WideSelection
{
    bool Required = false;
    std::size_t ArchiveLength = 0;

    explicit WideSelection(const WCHAR* path)
    {
        std::string encoded;
        Required = !ZipName::ToLegacyNameExact(path, encoded);
        ArchiveLength = encoded.size();
    }

    static BOOL WINAPI Inspect(void* context, const SalamanderSdk::UnicodeArchiveMemberV1* member)
    {
        auto& self = *static_cast<WideSelection*>(context);
        std::wstring name = member->Path;
        std::replace(name.begin(), name.end(), L'/', L'\\');
        if (member->IsDirectory && !name.empty() && name.back() == L'\\')
            name.pop_back();
        std::string encoded;
        if (!ZipName::ToLegacyNameExact(name, encoded) || encoded.size() > MAX_PATH - 5 ||
            encoded.size() + self.ArchiveLength + 1 >= MAX_PATH)
            self.Required = true;
        return TRUE;
    }
};

// Native ZIP column data are owned by the interface, not by individual W
// panel rows. The legacy interface continues to free each ordinary row.
class CZipWidePanelData final : public CPluginDataInterface
{
    SalamanderSdk::UnicodeArchivePanelMemberSinkV1 Sink;
    void* Context;
    std::vector<std::unique_ptr<CZIPFileData>> Records;
    BY_HANDLE_FILE_INFORMATION Identity{};
    FILE_BASIC_INFO Basic{};
    bool IdentityValid = false;

public:
    void CaptureIdentity(HANDLE source)
    {
        IdentityValid = GetFileInformationByHandle(source, &Identity) &&
            GetFileInformationByHandleEx(source, FileBasicInfo, &Basic, sizeof(Basic)) &&
            (Identity.nFileIndexHigh || Identity.nFileIndexLow);
    }
    bool MatchesIdentity(HANDLE source) const
    {
        BY_HANDLE_FILE_INFORMATION actual{};
        FILE_BASIC_INFO basic{};
        return IdentityValid && GetFileInformationByHandle(source, &actual) &&
            GetFileInformationByHandleEx(source, FileBasicInfo, &basic, sizeof(basic)) &&
            actual.dwVolumeSerialNumber == Identity.dwVolumeSerialNumber &&
            actual.nFileIndexHigh == Identity.nFileIndexHigh &&
            actual.nFileIndexLow == Identity.nFileIndexLow &&
            actual.nFileSizeHigh == Identity.nFileSizeHigh &&
            actual.nFileSizeLow == Identity.nFileSizeLow &&
            basic.LastWriteTime.QuadPart == Basic.LastWriteTime.QuadPart &&
            basic.ChangeTime.QuadPart == Basic.ChangeTime.QuadPart;
    }
    DWORD Error = ERROR_SUCCESS;
    CZipWidePanelData(SalamanderSdk::UnicodeArchivePanelMemberSinkV1 sink, void* context)
        : Sink(sink), Context(context) {}
    BOOL WINAPI CallReleaseForFiles() override { return FALSE; }
    BOOL WINAPI CallReleaseForDirs() override { return FALSE; }
    void WINAPI ReleasePluginData(CFileData&, BOOL) override {}
    void DetachSink() { Sink = nullptr; Context = nullptr; }

    static BOOL Collect(void* context, const SalamanderSdk::UnicodeArchiveMemberV1* member,
                        DWORD attributes, const FILETIME& time, BOOL unix)
    {
        auto& self = *static_cast<CZipWidePanelData*>(context);
        if (member->Index > INT_MAX)
        {
            self.Error = ERROR_NOT_SUPPORTED;
            return FALSE;
        }
        auto native = std::make_unique<CZIPFileData>(member->PackedSize, static_cast<int>(member->Index), unix);
        CFileData row{};
        row.Size.SetUI64(member->IsDirectory ? 0 : member->UnpackedSize);
        row.Attr = attributes & FILE_ATTTRIBUTE_MASK;
        if (member->IsDirectory)
            row.Attr |= FILE_ATTRIBUTE_DIRECTORY;
        else
            row.Attr &= ~FILE_ATTRIBUTE_DIRECTORY;
        if (member->IsEncrypted)
            row.Attr |= FILE_ATTRIBUTE_ENCRYPTED;
        row.LastWrite = time;
        row.Hidden = (row.Attr & FILE_ATTRIBUTE_HIDDEN) ? 1 : 0;
        row.IsLink = !member->IsDirectory && unix && ((member->Attributes >> 16) & 0170000u) == 0120000u;
        row.IconOverlayIndex = ICONOVERLAYINDEX_NOTUSED;
        row.PluginData = reinterpret_cast<DWORD_PTR>(native.get());
        self.Records.push_back(std::move(native));
        return self.Sink(self.Context, member, &row);
    }
};

DWORD ListZipPanel(const WCHAR* path, SalamanderSdk::UnicodeArchivePanelMemberSinkV1 sink,
                   void* context, bool choose, BOOL& useWide, CPluginDataInterfaceAbstract*& pluginData)
{
    useWide = FALSE;
    pluginData = nullptr;
    if (!SalamanderGeneral || !path || !*path || !sink)
        return ERROR_INVALID_PARAMETER;

    CZipList zip;
    bool opened = false;
    WideSelection selection(path);
    auto data = std::make_unique<CZipWidePanelData>(sink, context);
    DWORD error;
    if (choose)
    {
        error = zip.ListMembersW(path, WideSelection::Inspect, &selection, nullptr, &opened);
        if (error != ERROR_SUCCESS)
        {
            // The strict reader cannot open all split/legacy repair layouts.
            // Selection may decline before any W enumeration was delivered
            // to the host. The explicit W endpoint never falls back.
            if (!opened && (error == ERROR_BAD_FORMAT || error == ERROR_NOT_SUPPORTED ||
                            error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND ||
                            error == ERROR_ACCESS_DENIED || error == ERROR_SHARING_VIOLATION))
                return ERROR_SUCCESS;
            return error;
        }
        if (!selection.Required)
            return ERROR_SUCCESS; // no row or interface published
        // Same retained, read-only handle: no stale metadata from a probe
        // of a different file, and no password dialogs during selection.
        error = zip.VisitOpenedWideMembers(nullptr, data.get(), CZipWidePanelData::Collect);
    }
    else
        error = zip.ListMembersW(path, nullptr, data.get(), CZipWidePanelData::Collect);
    if (data->Error != ERROR_SUCCESS)
        return data->Error;
    if (error != ERROR_SUCCESS)
        return error;
    data->CaptureIdentity(zip.ZipFile->File);
    data->DetachSink();
    useWide = TRUE;
    pluginData = data.release();
    return ERROR_SUCCESS;
}

BOOL WINAPI ListZipPanelIfRequiredW(const WCHAR* path, SalamanderSdk::UnicodeArchivePanelMemberSinkV1 sink,
                                    void* context, BOOL* useWide, CPluginDataInterfaceAbstract** pluginData)
{
    if (!useWide || !pluginData)
    {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    *useWide = FALSE;
    *pluginData = nullptr;
    DWORD error;
    try { error = ListZipPanel(path, sink, context, true, *useWide, *pluginData); }
    catch (const std::bad_alloc&) { error = ERROR_NOT_ENOUGH_MEMORY; }
    catch (...) { error = ERROR_INVALID_DATA; }
    SetLastError(error);
    return error == ERROR_SUCCESS;
}

BOOL WINAPI ListZipPanelW(const WCHAR* path, SalamanderSdk::UnicodeArchivePanelMemberSinkV1 sink,
                          void* context, CPluginDataInterfaceAbstract** pluginData)
{
    if (!pluginData)
    {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    *pluginData = nullptr;
    BOOL useWide = FALSE;
    DWORD error;
    try { error = ListZipPanel(path, sink, context, false, useWide, *pluginData); }
    catch (const std::bad_alloc&) { error = ERROR_NOT_ENOUGH_MEMORY; }
    catch (...) { error = ERROR_INVALID_DATA; }
    SetLastError(error);
    return error == ERROR_SUCCESS && useWide;
}

// Reuse the localized password dialog resource with a Unicode dialog proc.
// Unlike the legacy dialog no secret or member name is passed to ANSI traces.
// The W route uses explicit UTF-8 bytes; the legacy route remains unchanged.
struct WidePassword
{
    const WCHAR* Member;
    WCHAR Text[129]{};
    char Bytes[4 * 128 + 1]{};
    std::size_t Length = 0;
    explicit WidePassword(const WCHAR* member) : Member(member) {}
    ~WidePassword()
    {
        SecureZeroMemory(Text, sizeof(Text));
        SecureZeroMemory(Bytes, sizeof(Bytes));
    }
    WidePassword(const WidePassword&) = delete;
    WidePassword& operator=(const WidePassword&) = delete;
};

INT_PTR CALLBACK WidePasswordProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    auto* value = reinterpret_cast<WidePassword*>(GetWindowLongPtrW(dialog, DWLP_USER));
    if (message == WM_INITDIALOG)
    {
        value = reinterpret_cast<WidePassword*>(lParam);
        SetWindowLongPtrW(dialog, DWLP_USER, reinterpret_cast<LONG_PTR>(value));
        if (!value || !SetDlgItemTextW(dialog, IDC_FILE, value->Member))
        {
            EndDialog(dialog, IDCANCEL);
            return TRUE;
        }
        SendDlgItemMessageW(dialog, IDC_PASSWORD, EM_SETLIMITTEXT, 128, 0);
        // A W batch cannot publish a subset: skip/skip-all mean cancellation.
        EnableWindow(GetDlgItem(dialog, IDC_SKIP), FALSE);
        EnableWindow(GetDlgItem(dialog, IDC_SKIPALL), FALSE);
        return TRUE;
    }
    if (message == WM_COMMAND && value)
    {
        switch (LOWORD(wParam))
        {
        case IDOK:
        {
            const HWND edit = GetDlgItem(dialog, IDC_PASSWORD);
            if (!edit || GetWindowTextLengthW(edit) > 128)
            {
                EndDialog(dialog, IDCANCEL);
                return TRUE;
            }
            const int units = GetWindowTextW(edit, value->Text, 129);
            const int length = units ? WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value->Text, units,
                value->Bytes, static_cast<int>(sizeof(value->Bytes)), nullptr, nullptr) : 0;
            SecureZeroMemory(value->Text, sizeof(value->Text));
            if (units && !length)
            {
                EndDialog(dialog, IDCANCEL);
                return TRUE;
            }
            value->Length = static_cast<std::size_t>(length);
            SetWindowTextW(edit, L"");
            EndDialog(dialog, IDOK);
            return TRUE;
        }
        case IDCANCEL:
        case IDC_SKIP:
        case IDC_SKIPALL:
            EndDialog(dialog, IDCANCEL);
            return TRUE;
        }
    }
    return FALSE;
}

BOOL WINAPI ExtractZipFilesW(CSalamanderForOperationsAbstract* operations, const WCHAR* path,
                              const SalamanderSdk::UnicodeArchiveMemberV1* expected, DWORD count,
                              const SalamanderSdk::UnicodeArchiveOutputV1* output)
{
    DWORD error = ERROR_INVALID_PARAMETER;
    try
    {
        if (SalamanderGeneral && operations && operations->ProgressGetHWND() && path && *path &&
            expected && count && output && output->Size == sizeof(*output) && output->WriteMember && output->CompleteMember)
        {
            const WCHAR* encrypted = nullptr;
            error = ERROR_SUCCESS;
            for (DWORD i = 0; i < count; ++i)
            {
                if (expected[i].Size != sizeof(expected[i]) || !expected[i].Path || !*expected[i].Path ||
                    expected[i].IsDirectory || expected[i].IsAnti)
                {
                    error = ERROR_INVALID_DATA;
                    break;
                }
                if (!encrypted && expected[i].IsEncrypted)
                    encrypted = expected[i].Path;
            }
            if (error == ERROR_SUCCESS)
            {
                WidePassword password(encrypted);
                const std::string_view* supplied = nullptr;
                std::string_view bytes;
                if (encrypted)
                {
                    if (DialogBoxParamW(HLanguage, MAKEINTRESOURCEW(IDD_PASSWORD), operations->ProgressGetHWND(),
                                        WidePasswordProc, reinterpret_cast<LPARAM>(&password)) != IDOK)
                        error = ERROR_CANCELLED;
                    else
                    {
                        bytes = std::string_view(password.Bytes, password.Length);
                        supplied = &bytes;
                    }
                }
                if (error == ERROR_SUCCESS)
                {
                    CZipList zip;
                    error = zip.TransferWideFiles(operations, path, expected, count, output, supplied);
                }
            }
        }
    }
    catch (const std::bad_alloc&) { error = ERROR_NOT_ENOUGH_MEMORY; }
    catch (...) { error = ERROR_INVALID_DATA; }
    SetLastError(error);
    return error == ERROR_SUCCESS;
}
// One retained original and one exclusively created same-directory stage.
// Completed stages and recovery artifacts are retained and named on failure.
struct ZipMutationHandle
{
    HANDLE Value = INVALID_HANDLE_VALUE;
    ~ZipMutationHandle() { if (Value != INVALID_HANDLE_VALUE) CloseHandle(Value); }
    HANDLE Release() { HANDLE result = Value; Value = INVALID_HANDLE_VALUE; return result; }
};

DWORD CreateZipFile(CSalamanderForOperationsAbstract* operations, const WCHAR* path,
    HANDLE source, const WCHAR* member)
{
    if (!operations || !path || !*path || source == INVALID_HANDLE_VALUE || !member || !*member)
        return ERROR_INVALID_PARAMETER;
    const std::wstring destination(path);
    Salamander::Utf16PathError validation;
    Salamander::Utf16DiskPath checked;
    if (destination.back() == L'\\' || !Salamander::Utf16DiskPath::TryCreateAbsolute(
            std::u16string(destination.begin(), destination.end()), checked, validation))
        return ERROR_INVALID_NAME;
    std::wstring extended;
    DWORD error = ERROR_SUCCESS;
    if (!Salamander::TryMakeExtendedLengthPath(path, extended, error))
        return error;

    Salamander::ArchiveMutationParentPins parents;
    error = parents.Open(extended);
    if (error != ERROR_SUCCESS)
        return error;
    auto requireAbsent = [&]() -> DWORD {
        if (GetFileAttributesW(extended.c_str()) != INVALID_FILE_ATTRIBUTES)
            return ERROR_ALREADY_EXISTS;
        const DWORD lookup = GetLastError();
        return lookup == ERROR_FILE_NOT_FOUND ? ERROR_SUCCESS : lookup;
    };
    error = requireAbsent();
    if (error != ERROR_SUCCESS)
        return error;

    // Use the existing ZIP options resource and compression configuration.
    // Extended modes not implemented by this new writer are unavailable,
    // never silently converted into a different archive type.
    CConfiguration configuration = ::Config;
    CExtendedOptions options;
    if (configuration.ShowExOptions)
    {
        CPackDialog dialog(SalamanderGeneral->GetMainWindowHWND(), nullptr,
            &configuration, &options, "", PD_NEWARCHIVE, path);
        if (dialog.Proceed() != IDOK)
            return ERROR_CANCELLED;
        ::Config = configuration;
    }
    if (options.Action != PA_NORMAL || options.Encrypt || !parents.StillOrdinary())
        return ERROR_NOT_SUPPORTED;
    error = requireAbsent();
    if (error != ERROR_SUCCESS)
        return error;

    operations->OpenProgressDialog(LoadStr(IDS_CREAETARCH), FALSE, nullptr, FALSE);
    struct ProgressClose
    {
        CSalamanderForOperationsAbstract* Operations;
        ~ProgressClose() { Operations->CloseProgressDialog(); }
    } progress{operations};
    if (!operations->ProgressGetHWND())
        return ERROR_GEN_FAILURE;
    Salamander::ArchiveMutationStage stage;
    error = stage.CreateForTarget(path);
    if (error != ERROR_SUCCESS)
        return error;
    try
    {
        ZipMutationHandle writer;
        error = stage.DuplicateForWriter(writer.Value);
        if (error == ERROR_SUCCESS)
            error = WriteWideZipMember(source, writer.Value, member,
                configuration.Level, configuration.TimeToNewestFile, operations);
    }
    catch (const std::bad_alloc&) { error = ERROR_NOT_ENOUGH_MEMORY; }
    catch (...) { error = ERROR_INVALID_DATA; }
    if (error == ERROR_SUCCESS && !parents.StillOrdinary())
        error = ERROR_ACCESS_DENIED;
    if (error == ERROR_SUCCESS && !operations->ProgressAddSize(0, TRUE))
        error = ERROR_CANCELLED;
    if (error != ERROR_SUCCESS)
    {
        const DWORD cleanup = stage.Close();
        return cleanup == ERROR_SUCCESS ? error : cleanup;
    }
    // Once staging is complete, preserve it on flush/publication failure.
    // No overwrite, no source deletion and no legacy retry.
    operations->ProgressEnableCancel(FALSE);
    error = stage.Complete();
    if (error == ERROR_SUCCESS)
        error = stage.Publish(path, false);
    const DWORD cleanup = stage.Close();
    if (error == ERROR_SUCCESS)
        error = cleanup;
    if (error != ERROR_SUCCESS)
    {
        std::wstring message = L"ZIP creation or publication failed.\n\nArchive: ";
        message += path;
        message += L"\nStaging name (may already have been published): ";
        message += stage.Path();
        message += L"\n\nDo not overwrite or delete either file by name alone.\nError: ";
        message += std::to_wstring(error);
        MessageBoxW(operations->ProgressGetHWND(), message.c_str(), L"ZIP", MB_OK | MB_ICONEXCLAMATION);
    }
    return error;
}

BOOL WINAPI CreateZipFileW(CSalamanderForOperationsAbstract* operations, const WCHAR* path,
    HANDLE source, const WCHAR* member)
{
    DWORD error;
    try { error = CreateZipFile(operations, path, source, member); }
    catch (const std::bad_alloc&) { error = ERROR_NOT_ENOUGH_MEMORY; }
    catch (...) { error = ERROR_INVALID_DATA; }
    SetLastError(error);
    return error == ERROR_SUCCESS;
}

DWORD PublishZipReplacement(CSalamanderForOperationsAbstract* operations, const WCHAR* path,
    Salamander::ArchiveMutationOriginal& original, Salamander::ArchiveMutationStage& stage, DWORD error)
{
    if (error != ERROR_SUCCESS)
    {
        const DWORD cleanup = stage.Close();
        return cleanup == ERROR_SUCCESS ? error : cleanup;
    }
    if (!operations->ProgressAddSize(0, TRUE))
    {
        const DWORD cleanup = stage.Close();
        return cleanup == ERROR_SUCCESS ? ERROR_CANCELLED : cleanup;
    }
    // No cancel or message-pumping window between completed staging and
    // the recovery-protected publication sequence.
    operations->ProgressEnableCancel(FALSE);
    error = stage.Complete();
    if (error == ERROR_SUCCESS)
        error = original.Replace(stage);
    const DWORD cleanup = stage.Close();
    if (error == ERROR_SUCCESS)
        error = cleanup;
    if (error != ERROR_SUCCESS)
    {
        // Recovery names are native paths; never feed them to a legacy
        // narrow diagnostic or suggest deleting them by name.
        std::wstring message = L"ZIP publication or recovery failed.\n\nArchive: ";
        message += path;
        message += L"\nStaging name (may have been published): ";
        message += stage.Path();
        if (original.NeedsRecovery())
        {
            message += L"\nOriginal recovery name: ";
            message += original.RecoveryPath();
            message += L"\nRecovery record: ";
            message += original.RecordPath();
        }
        message += L"\n\nDo not overwrite or delete these files by name alone.\nError: ";
        message += std::to_wstring(error);
        MessageBoxW(operations->ProgressGetHWND(), message.c_str(), L"ZIP", MB_OK | MB_ICONEXCLAMATION);
    }
    return error;
}

DWORD UpdateZipFile(CSalamanderForOperationsAbstract* operations, const WCHAR* path,
    HANDLE source, const WCHAR* member, const BY_HANDLE_FILE_INFORMATION* expectedArchive, BOOL overwrite)
{
    if (!operations || !path || !*path || source == INVALID_HANDLE_VALUE ||
        !member || !*member || !expectedArchive)
        return ERROR_INVALID_PARAMETER;
    Salamander::ArchiveMutationOriginal original;
    DWORD error = original.Open(path);
    if (error != ERROR_SUCCESS)
        return error;
    ZipMutationHandle archive;
    error = original.DuplicateForReader(archive.Value);
    if (error != ERROR_SUCCESS)
        return error;
    BY_HANDLE_FILE_INFORMATION actual{};
    if (!GetFileInformationByHandle(archive.Value, &actual))
        return GetLastError();
    if (actual.dwVolumeSerialNumber != expectedArchive->dwVolumeSerialNumber ||
        actual.nFileIndexHigh != expectedArchive->nFileIndexHigh ||
        actual.nFileIndexLow != expectedArchive->nFileIndexLow ||
        actual.nFileSizeHigh != expectedArchive->nFileSizeHigh ||
        actual.nFileSizeLow != expectedArchive->nFileSizeLow ||
        CompareFileTime(&actual.ftLastWriteTime, &expectedArchive->ftLastWriteTime) != 0)
        return ERROR_INVALID_DATA;

    CConfiguration configuration = ::Config;
    CExtendedOptions options;
    if (configuration.ShowExOptions)
    {
        CPackDialog dialog(SalamanderGeneral->GetMainWindowHWND(), nullptr,
            &configuration, &options, "", overwrite ? PD_NEWARCHIVE : 0, path);
        if (dialog.Proceed() != IDOK)
            return ERROR_CANCELLED;
        ::Config = configuration;
    }
    if (options.Action != PA_NORMAL || options.Encrypt)
        return ERROR_NOT_SUPPORTED;

    operations->OpenProgressDialog(LoadStr(overwrite ? IDS_CREAETARCH : IDS_ADDTOARCHIVE), FALSE, nullptr, FALSE);
    struct ProgressClose
    {
        CSalamanderForOperationsAbstract* Operations;
        ~ProgressClose() { Operations->CloseProgressDialog(); }
    } progress{operations};
    if (!operations->ProgressGetHWND())
        return ERROR_GEN_FAILURE;

    Salamander::ArchiveMutationStage stage;
    error = stage.CreateForTarget(path, true);
    if (error != ERROR_SUCCESS)
        return error;
    try
    {
        ZipMutationHandle writer;
        error = stage.DuplicateForWriter(writer.Value);
        if (error == ERROR_SUCCESS)
        {
            if (overwrite)
            {
                CloseHandle(archive.Release());
                error = WriteWideZipMember(source, writer.Value, member,
                    configuration.Level, configuration.TimeToNewestFile, operations);
            }
            else
            {
                CZipList zip;
                error = zip.RewriteWideAddition(archive.Release(), writer.Value, source, member,
                    configuration.Level, configuration.TimeToNewestFile, operations);
            }
        }
    }
    catch (const std::bad_alloc&) { error = ERROR_NOT_ENOUGH_MEMORY; }
    catch (...) { error = ERROR_INVALID_DATA; }
    return PublishZipReplacement(operations, path, original, stage, error);
}

BOOL WINAPI UpdateZipFileW(CSalamanderForOperationsAbstract* operations, const WCHAR* path, HANDLE source,
    const WCHAR* member, const BY_HANDLE_FILE_INFORMATION* expectedArchive, BOOL overwrite)
{
    DWORD error;
    try { error = UpdateZipFile(operations, path, source, member, expectedArchive, overwrite); }
    catch (const std::bad_alloc&) { error = ERROR_NOT_ENOUGH_MEMORY; }
    catch (...) { error = ERROR_INVALID_DATA; }
    SetLastError(error);
    return error == ERROR_SUCCESS;
}

DWORD DeleteZipMembers(CSalamanderForOperationsAbstract* operations, const WCHAR* path,
    CPluginDataInterfaceAbstract* panelData, const SalamanderSdk::UnicodeArchiveMemberV1* snapshot,
    DWORD memberCount, const DWORD* selected, DWORD selectedCount)
{
    if (!operations || !operations->ProgressGetHWND() || !path || !*path ||
        !panelData || !snapshot || !memberCount || !selected || !selectedCount)
        return ERROR_INVALID_PARAMETER;
    auto* panel = dynamic_cast<CZipWidePanelData*>(panelData);
    if (!panel)
        return ERROR_INVALID_DATA;
    Salamander::ArchiveMutationOriginal original;
    DWORD error = original.Open(path);
    if (error != ERROR_SUCCESS)
        return error;
    ZipMutationHandle source;
    error = original.DuplicateForReader(source.Value);
    if (error != ERROR_SUCCESS)
        return error;
    if (!panel->MatchesIdentity(source.Value))
        return ERROR_INVALID_DATA;

    Salamander::ArchiveMutationStage stage;
    error = stage.CreateForTarget(path, true);
    if (error != ERROR_SUCCESS)
        return error;
    try
    {
        ZipMutationHandle writer;
        error = stage.DuplicateForWriter(writer.Value);
        if (error == ERROR_SUCCESS)
        {
            CZipList zip;
            error = zip.RewriteWideDeletion(source.Release(), writer.Value, snapshot, memberCount,
                                            selected, selectedCount, operations);
        } // release duplicate reader/writer before any rename
    }
    catch (const std::bad_alloc&) { error = ERROR_NOT_ENOUGH_MEMORY; }
    catch (...) { error = ERROR_INVALID_DATA; }
    return PublishZipReplacement(operations, path, original, stage, error);
}

BOOL WINAPI DeleteZipMembersW(CSalamanderForOperationsAbstract* operations, const WCHAR* path,
    CPluginDataInterfaceAbstract* panelData, const SalamanderSdk::UnicodeArchiveMemberV1* snapshot,
    DWORD memberCount, const DWORD* selected, DWORD selectedCount)
{
    DWORD error;
    try { error = DeleteZipMembers(operations, path, panelData, snapshot, memberCount, selected, selectedCount); }
    catch (const std::bad_alloc&) { error = ERROR_NOT_ENOUGH_MEMORY; }
    catch (...) { error = ERROR_INVALID_DATA; }
    SetLastError(error);
    return error == ERROR_SUCCESS;
}
} // namespace

extern "C" BOOL WINAPI SalamanderPluginQueryUnicodeArchivePanelListing(
    DWORD version, DWORD capacity, SalamanderSdk::UnicodeArchivePanelListingV1* output)
{
    if (output && version == SalamanderSdk::UnicodeArchivePanelListingVersion3 &&
        capacity >= sizeof(SalamanderSdk::UnicodeArchivePanelListingV3))
    {
        auto* v3 = reinterpret_cast<SalamanderSdk::UnicodeArchivePanelListingV3*>(output);
        *v3 = {static_cast<DWORD>(sizeof(*v3)), version, ListZipPanelIfRequiredW};
        return TRUE;
    }
    if (!output || version != SalamanderSdk::UnicodeArchivePanelListingVersion1 ||
        capacity < sizeof(SalamanderSdk::UnicodeArchivePanelListingV1))
        return FALSE;
    *output = {static_cast<DWORD>(sizeof(*output)), version, ListZipPanelW};
    return TRUE;
}

extern "C" BOOL WINAPI SalamanderPluginQueryUnicodeArchiveExtraction(
    DWORD version, DWORD capacity, SalamanderSdk::UnicodeArchiveExtractionV1* output)
{
    if (!output || version != SalamanderSdk::UnicodeArchiveExtractionVersion1 ||
        capacity < sizeof(SalamanderSdk::UnicodeArchiveExtractionV1))
        return FALSE;
    *output = {static_cast<DWORD>(sizeof(*output)), version, ExtractZipFilesW};
    return TRUE;
}

extern "C" BOOL WINAPI SalamanderPluginQueryUnicodeArchiveDeletion(
    DWORD version, DWORD capacity, SalamanderSdk::UnicodeArchiveDeletionV1* output)
{
    if (!output || version != SalamanderSdk::UnicodeArchiveDeletionVersion1 ||
        capacity < sizeof(SalamanderSdk::UnicodeArchiveDeletionV1))
        return FALSE;
    *output = {static_cast<DWORD>(sizeof(*output)), version, DeleteZipMembersW};
    return TRUE;
}

extern "C" BOOL WINAPI SalamanderPluginQueryUnicodeArchiveCreation(
    DWORD version, DWORD capacity, SalamanderSdk::UnicodeArchiveCreationV1* output)
{
    if (!output || version != SalamanderSdk::UnicodeArchiveCreationVersion1 ||
        capacity < sizeof(SalamanderSdk::UnicodeArchiveCreationV1))
        return FALSE;
    *output = {static_cast<DWORD>(sizeof(*output)), version, CreateZipFileW};
    return TRUE;
}

extern "C" BOOL WINAPI SalamanderPluginQueryUnicodeArchiveUpdate(
    DWORD version, DWORD capacity, SalamanderSdk::UnicodeArchiveUpdateV1* output)
{
    if (!output || version != SalamanderSdk::UnicodeArchiveUpdateVersion1 ||
        capacity < sizeof(SalamanderSdk::UnicodeArchiveUpdateV1))
        return FALSE;
    *output = {static_cast<DWORD>(sizeof(*output)), version, UpdateZipFileW};
    return TRUE;
}

// plugin interface object whose methods Salamander calls
CPluginInterface PluginInterface;
// additional parts of the CPluginInterface
CPluginInterfaceForArchiver InterfaceForArchiver;
CPluginInterfaceForMenuExt InterfaceForMenuExt;

// general Salamander interface available from plugin startup to shutdown
CSalamanderGeneralAbstract* SalamanderGeneral = NULL;

// interface for convenient file operations
CSalamanderSafeFileAbstract* SalamanderSafeFile = NULL;

// Interface for AES encryption
CSalamanderCryptAbstract* SalamanderCrypt = NULL;

// Interface for BZIP2 de/compression
CSalamanderBZIP2Abstract* SalamanderBZIP2;

// variable definition for "dbg.h"
CSalamanderDebugAbstract* SalamanderDebug = NULL;

// interface providing customized Windows controls used in Salamander
CSalamanderGUIAbstract* SalamanderGUI = NULL;

// configuration key definitions
const char* CONFIG_LEVEL = "Level";
const char* CONFIG_ENCRYPTMETHOD = "Encryption Method";
const char* CONFIG_NOEMPTYDIRS = "No Empty Dirs";
const char* CONFIG_BACKUPZIP = "Backup ZIP";
const char* CONFIG_SHOWEXOPT = "Show Extended Options";
const char* CONFIG_TIMETONEWESTFILE = "Time To Newest File";
const char* CONFIG_VOLSIZECACHE = "Volume Size %d";
const char* CONFIG_VOLSIZECACHE1 = "Volume Size 1";
const char* CONFIG_VOLSIZECACHE2 = "Volume Size 2";
const char* CONFIG_VOLSIZECACHE3 = "Volume Size 3";
const char* CONFIG_VOLSIZECACHE4 = "Volume Size 4";
const char* CONFIG_VOLSIZECACHE5 = "Volume Size 5";
const char* CONFIG_VOLSIZEUNITS = "Volume Size Units %d";
const char* CONFIG_VOLSIZEUNITS1 = "Volume Size Units 1";
const char* CONFIG_VOLSIZEUNITS2 = "Volume Size Units 2";
const char* CONFIG_VOLSIZEUNITS3 = "Volume Size Units 3";
const char* CONFIG_VOLSIZEUNITS4 = "Volume Size Units 4";
const char* CONFIG_VOLSIZEUNITS5 = "Volume Size Units 5";
const char* CONFIG_LASTUSEDAUTO = "Last Used Auto";
const char* CONFIG_AUTOEXPANDMV = "Auto Expand MV";
const char* CONFIG_VERSION = "Version";
const char* CONFIG_DEFSFX = "Default Sfx File";
const char* CONFIG_SFXLAST = "Last Used Sfx Settings";
const char* CONFIG_SFXLASTSIZE = "Last Used Sfx Settings Size";
const char* CONFIG_SFXFAV_KEY = "Favorities";
const char* CONFIG_SFXFAVCOUNT = "Number Of Favorities";
const char* CONFIG_SFXFAVNAME = "Favorite %d Name";
const char* CONFIG_SFXFAVSIZE = "Favorite %d Size";
const char* CONFIG_SFXFAVDATA = "Favorite %d Data";
const char* CONFIG_SFXLASTEXPORTPATH = "Last Export Path";
const char* CONFIG_SALVER = "Salamander Version";
const char* CONFIG_CHLANG = "Change Language Reaction";
const char* CONFIG_WINZIPNAMES = "Winzip Names";

const char* CONFIG_LIST_INFO_PACKED_SIZE = "List Info Packed Size";
const char* CONFIG_COL_PACKEDSIZE_FIXEDWIDTH = "Column PackedSize FixedWidth";
const char* CONFIG_COL_PACKEDSIZE_WIDTH = "Column PackedSize Width";

// menu command ID definitions
#define MID_CREATESFX 1
#define MID_REPAIR 2
#define MID_TEST 3
#define MID_COMMENT 4

//
// ****************************************************************************
// SalamanderPluginGetReqVer
//

int WINAPI SalamanderPluginGetReqVer()
{
    CALL_STACK_MESSAGE_NONE
    return LAST_VERSION_OF_SALAMANDER;
}

//
// ****************************************************************************
// SalamanderPluginEntry
//

CPluginInterfaceAbstract* WINAPI SalamanderPluginEntry(CSalamanderPluginEntryAbstract* salamander)
{
    CALL_STACK_MESSAGE_NONE
    // set up SalamanderDebug for "dbg.h"
    SalamanderDebug = salamander->GetSalamanderDebug();

    CALL_STACK_MESSAGE1("SalamanderPluginEntry()");

    // ensure the plugin runs on the current Salamander version or newer
    if (salamander->GetVersion() < LAST_VERSION_OF_SALAMANDER)
    { // reject older versions
        MessageBox(salamander->GetParentWindow(),
                   REQUIRE_LAST_VERSION_OF_SALAMANDER,
                   "ZIP" /* do not translate */, MB_OK | MB_ICONERROR);
        return NULL;
    }

    // load the language module (.slg)
    HLanguage = salamander->LoadLanguageModule(salamander->GetParentWindow(), "ZIP" /* do not translate */);
    if (HLanguage == NULL)
        return NULL;

    // obtain the general Salamander interfaces
    SalamanderGeneral = salamander->GetSalamanderGeneral();
    SalamanderSafeFile = salamander->GetSalamanderSafeFile();
    SalamanderCrypt = SalamanderGeneral->GetSalamanderCrypt();
    SalamanderBZIP2 = SalamanderGeneral->GetSalamanderBZIP2();

    // obtain the interface providing customized Windows controls used in Salamander
    SalamanderGUI = salamander->GetSalamanderGUI();

    SalamanderGeneral->SetHelpFileName("zip.chm");

    /*
        // beta is valid until the end of February 2001
      SYSTEMTIME st;
      GetLocalTime(&st);
      if (st.wYear == 2001 && st.wMonth > 2 || st.wYear > 2001)
      {
        SalamanderGeneral->ShowMessageBox(LoadStr(IDS_EXPIRE), LoadStr(IDS_PLUGINNAME), MSGBOX_INFO);
        return NULL;
      }
      */

    // provide the basic plugin information
    salamander->SetBasicPluginData(LoadStr(IDS_PLUGINNAME),
                                   FUNCTION_PANELARCHIVERVIEW | FUNCTION_PANELARCHIVEREDIT |
                                       FUNCTION_CUSTOMARCHIVERPACK | FUNCTION_CUSTOMARCHIVERUNPACK |
                                       FUNCTION_CONFIGURATION | FUNCTION_LOADSAVECONFIGURATION,
                                   VERSINFO_VERSION_NO_PLATFORM,
                                   VERSINFO_COPYRIGHT,
                                   LoadStr(IDS_PLUGIN_DESCRIPTION),
                                   "ZIP" /* DO NOT TRANSLATE */, "zip;pk3;pk4;jar");

    // register the plugin home page URL
    salamander->SetPluginHomePageURL("www.altap.cz");

    return &PluginInterface;
}

//
// ****************************************************************************
// CPluginInterface
//

void CPluginInterface::About(HWND parent)
{
    char buf[1000];
    _snprintf_s(buf, _TRUNCATE,
                "%s " VERSINFO_VERSION "\n\n" VERSINFO_COPYRIGHT "\n\n"
                "%s",
                LoadStr(IDS_PLUGINNAME),
                LoadStr(IDS_PLUGIN_DESCRIPTION));
    SalamanderGeneral->SalMessageBox(parent, buf, LoadStr(IDS_ABOUTPLUGINTITLE), MB_OK | MB_ICONINFORMATION);
}

BOOL CPluginInterface::Release(HWND parent, BOOL force)
{
    CALL_STACK_MESSAGE2("CPluginInterface::Release(, %d)", force);
    if (SfxLanguages)
        delete SfxLanguages;
    if (DefLanguage)
        delete DefLanguage;
    return TRUE;
}

void ValidateDefSfxFile()
{
    // ensure the file exists; otherwise use the first available one as default
    char path[MAX_PATH];
    char* file;
    GetModuleFileName(DLLInstance, path, MAX_PATH);
    SalamanderGeneral->CutDirectory(path);
    SalamanderGeneral->SalPathAppend(path, "sfx", MAX_PATH);
    SalamanderGeneral->SalPathAddBackslash(path, MAX_PATH);
    file = path + lstrlen(path);
    lstrcpy(file, Config.DefSfxFile);
    DWORD attr = SalamanderGeneral->SalGetFileAttributes(path);
    if (attr == 0xFFFFFFFF || attr & FILE_ATTRIBUTE_DIRECTORY)
    {
        WIN32_FIND_DATA fd;
        lstrcpy(file, "*.sfx");
        HANDLE find = FindFirstFile(path, &fd);
        while (find != INVALID_HANDLE_VALUE && fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        {
            if (!FindNextFile(find, &fd))
            {
                FindClose(find);
                find = INVALID_HANDLE_VALUE;
            }
        }
        if (find == INVALID_HANDLE_VALUE)
            *Config.DefSfxFile = 0;
        else
        {
            lstrcpy(Config.DefSfxFile, fd.cFileName);
            FindClose(find);
        }
    }
}

void CPluginInterface::LoadConfiguration(HWND parent, HKEY regKey, CSalamanderRegistryAbstract* registry)
{
    CALL_STACK_MESSAGE1("CPluginInterface::LoadConfiguration(, ,)");
    DWORD v;
    v = Config.CurSalamanderVersion;
    Config = DefConfig;
    Config.CurSalamanderVersion = v;
    if (regKey != NULL) // load from registry
    {
        registry->GetValue(regKey, CONFIG_LEVEL, REG_DWORD, &Config.Level, sizeof(DWORD));
        registry->GetValue(regKey, CONFIG_ENCRYPTMETHOD, REG_DWORD, &Config.EncryptMethod, sizeof(DWORD));
        if (registry->GetValue(regKey, CONFIG_NOEMPTYDIRS, REG_DWORD, &v, sizeof(DWORD)))
        {
            Config.NoEmptyDirs = (v != 0);
        }
        if (registry->GetValue(regKey, CONFIG_BACKUPZIP, REG_DWORD, &v, sizeof(DWORD)))
        {
            Config.BackupZip = (v != 0);
        }
        if (registry->GetValue(regKey, CONFIG_SHOWEXOPT, REG_DWORD, &v, sizeof(DWORD)))
        {
            Config.ShowExOptions = (v != 0);
        }
        if (registry->GetValue(regKey, CONFIG_TIMETONEWESTFILE, REG_DWORD, &v, sizeof(DWORD)))
        {
            Config.TimeToNewestFile = (v != 0);
        }

        char key1[64];
        char key2[64];
        char size[MAX_VOL_STR];
        DWORD units;
        int i;
        for (i = 0; i < 5; i++)
        {
            sprintf(key1, CONFIG_VOLSIZECACHE, i + 1);
            sprintf(key2, CONFIG_VOLSIZEUNITS, i + 1);
            if (registry->GetValue(regKey, key1, REG_SZ, size, MAX_VOL_STR) &&
                registry->GetValue(regKey, key2, REG_DWORD, &units, sizeof(DWORD)))
            {
                lstrcpy(Config.VolSizeCache[i], size);
                Config.VolSizeUnits[i] = units;
            }
            else
                break;
        }
        if (registry->GetValue(regKey, CONFIG_LASTUSEDAUTO, REG_DWORD, &v, sizeof(DWORD)))
        {
            Config.LastUsedAuto = (v != 0);
        }
        if (registry->GetValue(regKey, CONFIG_AUTOEXPANDMV, REG_DWORD, &v, sizeof(DWORD)))
        {
            Config.AutoExpandMV = (v != 0);
        }
        if (!registry->GetValue(regKey, CONFIG_VERSION, REG_DWORD, &Config.Version, sizeof(DWORD)))
        {
            Config.Version = 1; // beta 3 did not store this value in the configuration
        }
        registry->GetValue(regKey, CONFIG_DEFSFX, REG_SZ, Config.DefSfxFile, MAX_PATH);
        ValidateDefSfxFile();

        char* buffer = NULL;
        DWORD allocated = 0;
        DWORD siz;

        // load last used sfx settings
        *LastUsedSfxSet.Name = 0;
        if (registry->GetValue(regKey, CONFIG_SFXLASTSIZE, REG_DWORD, &siz, sizeof(DWORD)))
        {
            if (siz > allocated)
            {
                allocated = max(siz, allocated * 2);
                buffer = (char*)realloc(buffer, allocated);
            }
            if (registry->GetValue(regKey, CONFIG_SFXLAST, REG_BINARY, buffer, siz))
            {
                if (ExpandSfxSettings(&LastUsedSfxSet.Settings, buffer, siz) == siz)
                {
                    lstrcpy(LastUsedSfxSet.Name, "Last Used");
                }
            }
        }

        // load favorite options
        HKEY favKey;
        if (registry->OpenKey(regKey, CONFIG_SFXFAV_KEY, favKey))
        {
            int count;
            if (registry->GetValue(favKey, CONFIG_SFXFAVCOUNT, REG_DWORD, &count, sizeof(DWORD)))
            {
                char key[64];
                CFavoriteSfx temp;
                Favorities.Destroy();
                for (i = 0; i < count; i++)
                {
                    sprintf(key, CONFIG_SFXFAVSIZE, i + 1);
                    if (registry->GetValue(favKey, key, REG_DWORD, &siz, sizeof(DWORD)))
                    {
                        if (siz > allocated)
                        {
                            allocated = max(siz, allocated * 2);
                            buffer = (char*)realloc(buffer, allocated);
                        }
                        sprintf(key, CONFIG_SFXFAVDATA, i + 1);
                        if (registry->GetValue(favKey, key, REG_BINARY, buffer, siz))
                        {
                            if (ExpandSfxSettings(&temp.Settings, buffer, siz) == siz)
                            {
                                sprintf(key, CONFIG_SFXFAVNAME, i + 1);
                                if (registry->GetValue(favKey, key, REG_SZ, temp.Name, MAX_FAVNAME))
                                {
                                    CFavoriteSfx* newSetting = new CFavoriteSfx;
                                    if (newSetting)
                                        *newSetting = temp;
                                    if (!newSetting || !Favorities.Add(newSetting))
                                    {
                                        if (newSetting)
                                            delete newSetting;
                                        SalamanderGeneral->SalMessageBox(parent, LoadStr(IDS_ERRLOADCONFIG), LoadStr(IDS_PLUGINNAME), MB_OK | MB_ICONEXCLAMATION);
                                        break;
                                    }
                                }
                            }
                        }
                    }
                }
            }
            registry->CloseKey(favKey);
        }

        if (buffer)
            free(buffer);

        registry->GetValue(regKey, CONFIG_SFXLASTEXPORTPATH, REG_SZ, Config.LastExportPath, MAX_PATH);

        if (!registry->GetValue(regKey, CONFIG_SALVER, REG_DWORD, &v, sizeof(DWORD)))
            v = 0;
        if (!registry->GetValue(regKey, CONFIG_CHLANG, REG_DWORD, &Config.ChangeLangReaction, sizeof(DWORD)))
            Config.ChangeLangReaction = CLR_ASK;
        if (!registry->GetValue(regKey, CONFIG_WINZIPNAMES, REG_DWORD, &Config.WinZipNames, sizeof(DWORD)))
            Config.WinZipNames = TRUE;

        registry->GetValue(regKey, CONFIG_LIST_INFO_PACKED_SIZE, REG_DWORD, &Config.ListInfoPackedSize, sizeof(DWORD));
        registry->GetValue(regKey, CONFIG_COL_PACKEDSIZE_FIXEDWIDTH, REG_DWORD, &Config.ColumnPackedSizeFixedWidth, sizeof(DWORD));
        registry->GetValue(regKey, CONFIG_COL_PACKEDSIZE_WIDTH, REG_DWORD, &Config.ColumnPackedSizeWidth, sizeof(DWORD));
    }
    else
    {
        ValidateDefSfxFile();
    }
}

void CPluginInterface::SaveConfiguration(HWND parent, HKEY regKey, CSalamanderRegistryAbstract* registry)
{
    CALL_STACK_MESSAGE1("CPluginInterface::SaveConfiguration(, ,)");

    registry->SetValue(regKey, CONFIG_LEVEL, REG_DWORD, &Config.Level, sizeof(DWORD));
    registry->SetValue(regKey, CONFIG_ENCRYPTMETHOD, REG_DWORD, &Config.EncryptMethod, sizeof(DWORD));
    DWORD v = Config.NoEmptyDirs;
    registry->SetValue(regKey, CONFIG_NOEMPTYDIRS, REG_DWORD, &v, sizeof(DWORD));
    v = Config.BackupZip;
    registry->SetValue(regKey, CONFIG_BACKUPZIP, REG_DWORD, &v, sizeof(DWORD));
    v = Config.ShowExOptions;
    registry->SetValue(regKey, CONFIG_SHOWEXOPT, REG_DWORD, &v, sizeof(DWORD));
    v = Config.TimeToNewestFile;
    registry->SetValue(regKey, CONFIG_TIMETONEWESTFILE, REG_DWORD, &v, sizeof(DWORD));
    /*
  registry->SetValue(regKey, CONFIG_VOLSIZECACHE1, REG_BINARY, Config.VolSizeCache[0], MAX_VOL_STR);
  registry->SetValue(regKey, CONFIG_VOLSIZECACHE2, REG_BINARY, Config.VolSizeCache[1], MAX_VOL_STR);
  registry->SetValue(regKey, CONFIG_VOLSIZECACHE3, REG_BINARY, Config.VolSizeCache[2], MAX_VOL_STR);
  registry->SetValue(regKey, CONFIG_VOLSIZECACHE4, REG_BINARY, Config.VolSizeCache[3], MAX_VOL_STR);
  registry->SetValue(regKey, CONFIG_VOLSIZECACHE5, REG_BINARY, Config.VolSizeCache[4], MAX_VOL_STR);
  */
    registry->SetValue(regKey, CONFIG_VOLSIZECACHE1, REG_SZ, Config.VolSizeCache[0], -1);
    registry->SetValue(regKey, CONFIG_VOLSIZECACHE2, REG_SZ, Config.VolSizeCache[1], -1);
    registry->SetValue(regKey, CONFIG_VOLSIZECACHE3, REG_SZ, Config.VolSizeCache[2], -1);
    registry->SetValue(regKey, CONFIG_VOLSIZECACHE4, REG_SZ, Config.VolSizeCache[3], -1);
    registry->SetValue(regKey, CONFIG_VOLSIZECACHE5, REG_SZ, Config.VolSizeCache[4], -1);
    registry->SetValue(regKey, CONFIG_VOLSIZEUNITS1, REG_DWORD, &Config.VolSizeUnits[0], sizeof(DWORD));
    registry->SetValue(regKey, CONFIG_VOLSIZEUNITS2, REG_DWORD, &Config.VolSizeUnits[1], sizeof(DWORD));
    registry->SetValue(regKey, CONFIG_VOLSIZEUNITS3, REG_DWORD, &Config.VolSizeUnits[2], sizeof(DWORD));
    registry->SetValue(regKey, CONFIG_VOLSIZEUNITS4, REG_DWORD, &Config.VolSizeUnits[3], sizeof(DWORD));
    registry->SetValue(regKey, CONFIG_VOLSIZEUNITS5, REG_DWORD, &Config.VolSizeUnits[4], sizeof(DWORD));
    v = Config.LastUsedAuto;
    registry->SetValue(regKey, CONFIG_LASTUSEDAUTO, REG_DWORD, &v, sizeof(DWORD));
    v = Config.AutoExpandMV;
    registry->SetValue(regKey, CONFIG_AUTOEXPANDMV, REG_DWORD, &v, sizeof(DWORD));
    v = CURRENT_CONFIG_VERSION;
    registry->SetValue(regKey, CONFIG_VERSION, REG_DWORD, &v, sizeof(DWORD));
    registry->SetValue(regKey, CONFIG_DEFSFX, REG_SZ, Config.DefSfxFile, -1);

    char* buffer = NULL;
    DWORD allocated = 0;
    DWORD siz;

    //save last used sfx settings
    if (*LastUsedSfxSet.Name)
    {
        siz = PackSfxSettings(&LastUsedSfxSet.Settings, buffer, allocated);
        if (siz == -1)
            TRACE_E("chyba v PackSfxSettings.");
        else
        {
            if (registry->SetValue(regKey, CONFIG_SFXLAST, REG_BINARY, buffer, siz))
                registry->SetValue(regKey, CONFIG_SFXLASTSIZE, REG_DWORD, &siz, sizeof(DWORD));
        }
    }

    //save favorite sfx settings
    HKEY favKey;
    if (registry->CreateKey(regKey, CONFIG_SFXFAV_KEY, favKey))
    {
        registry->ClearKey(favKey);
        char key[64];
        int i;
        for (i = 0; i < Favorities.Count; i++)
        {
            CFavoriteSfx* fav = Favorities[i];

            sprintf(key, CONFIG_SFXFAVNAME, i + 1);
            if (!registry->SetValue(favKey, key, REG_SZ, fav->Name, -1))
                break;
            siz = PackSfxSettings(&fav->Settings, buffer, allocated);
            if (siz == -1)
            {
                TRACE_E("chyba v PackSfxSettings.");
                break;
            }
            sprintf(key, CONFIG_SFXFAVDATA, i + 1);
            if (!registry->SetValue(favKey, key, REG_BINARY, buffer, siz))
                break;
            sprintf(key, CONFIG_SFXFAVSIZE, i + 1);
            if (!registry->SetValue(favKey, key, REG_DWORD, &siz, sizeof(DWORD)))
                break;
        }
        registry->SetValue(favKey, CONFIG_SFXFAVCOUNT, REG_DWORD, &i, sizeof(DWORD));
        registry->CloseKey(favKey);
    }

    if (buffer)
        free(buffer);

    registry->SetValue(regKey, CONFIG_SFXLASTEXPORTPATH, REG_SZ, Config.LastExportPath, -1);
    registry->SetValue(regKey, CONFIG_CHLANG, REG_DWORD, &Config.ChangeLangReaction, sizeof(DWORD));
    registry->SetValue(regKey, CONFIG_SALVER, REG_DWORD, &Config.CurSalamanderVersion, sizeof(DWORD));
    registry->SetValue(regKey, CONFIG_WINZIPNAMES, REG_DWORD, &Config.WinZipNames, sizeof(DWORD));

    registry->SetValue(regKey, CONFIG_LIST_INFO_PACKED_SIZE, REG_DWORD, &Config.ListInfoPackedSize, sizeof(DWORD));
    registry->SetValue(regKey, CONFIG_COL_PACKEDSIZE_FIXEDWIDTH, REG_DWORD, &Config.ColumnPackedSizeFixedWidth, sizeof(DWORD));
    registry->SetValue(regKey, CONFIG_COL_PACKEDSIZE_WIDTH, REG_DWORD, &Config.ColumnPackedSizeWidth, sizeof(DWORD));
}

void CPluginInterface::Configuration(HWND parent)
{
    CALL_STACK_MESSAGE1("CPluginInterface::Configuration()");

    CConfigDialog dlg(parent, &Config);

    if (dlg.Proceed() == IDOK)
    {
        if (SalamanderGeneral->GetPanelPluginData(PANEL_LEFT) != NULL)
            SalamanderGeneral->PostRefreshPanelPath(PANEL_LEFT);
        if (SalamanderGeneral->GetPanelPluginData(PANEL_RIGHT) != NULL)
            SalamanderGeneral->PostRefreshPanelPath(PANEL_RIGHT);
    }
}

void CPluginInterface::Connect(HWND parent, CSalamanderConnectAbstract* salamander)
{
    CALL_STACK_MESSAGE1("CPluginInterface::Connect(,)");

    salamander->AddCustomPacker("ZIP (Plugin)", "zip", FALSE);
    salamander->AddCustomUnpacker("ZIP (Plugin)", "*.zip;*.pk3;*.jar",
                                  Config.Version < 2); // before SS 1.6 beta 4 there was no *.jar support -> restore it
    salamander->AddPanelArchiver("zip;pk3;jar", TRUE, FALSE);

    /* used by the export_mnu.py script that generates salmenu.mnu for Translator
   keep it in sync with the salamander->AddMenuItem() calls below...
MENU_TEMPLATE_ITEM PluginMenu[] = 
{
	{MNTT_PB, 0
	{MNTT_IT, IDS_MENUCOMMENT
	{MNTT_IT, IDS_MENUCREATESFX
//	{MNTT_IT, IDS_MENUREPAIR
	{MNTT_IT, IDS_MENUTEST
	{MNTT_PE, 0
};
*/

    salamander->AddMenuItem(-1, LoadStr(IDS_MENUCOMMENT), 0, MID_COMMENT, TRUE, 0, 0,
                            MENU_SKILLLEVEL_INTERMEDIATE | MENU_SKILLLEVEL_ADVANCED);
    salamander->AddMenuItem(-1, LoadStr(IDS_MENUCREATESFX), 0, MID_CREATESFX, TRUE, 0, 0,
                            MENU_SKILLLEVEL_ALL);
    //salamander->AddMenuItem(LoadStr(IDS_MENUREPAIR), 0, MID_REPAIR, TRUE, 0, 0);
    salamander->AddMenuItem(-1, LoadStr(IDS_MENUTEST), 0, MID_TEST, TRUE, 0, 0, MENU_SKILLLEVEL_ALL);

    if (Config.Version < 2) // before SS 1.6 beta 4
    {
        salamander->AddPanelArchiver("jar", TRUE, TRUE); // no JAR entry was present -> add it
    }

    // assign the plugin icon
    HBITMAP hBmp = (HBITMAP)LoadImage(DLLInstance, MAKEINTRESOURCE(IDB_ZIP),
                                      IMAGE_BITMAP, 16, 16, LR_DEFAULTCOLOR);
    salamander->SetBitmapWithIcons(hBmp);
    DeleteObject(hBmp);
    salamander->SetPluginIcon(0);
    salamander->SetPluginMenuAndToolbarIcon(0);
}

void CPluginInterface::ReleasePluginDataInterface(CPluginDataInterfaceAbstract* pluginData)
{
    delete ((CPluginDataInterface*)pluginData);
}

CPluginInterfaceForArchiverAbstract*
CPluginInterface::GetInterfaceForArchiver()
{
    CALL_STACK_MESSAGE_NONE
    return &InterfaceForArchiver;
}

CPluginInterfaceForMenuExtAbstract*
CPluginInterface::GetInterfaceForMenuExt()
{
    CALL_STACK_MESSAGE_NONE
    return &InterfaceForMenuExt;
}

//
// ****************************************************************************
// CPluginInterfaceForMenuExt
//

DWORD
CPluginInterfaceForMenuExt::GetMenuItemState(int id, DWORD eventMask)
{
    CALL_STACK_MESSAGE3("CPluginInterfaceForMenuExt::GetMenuItemState(%d, 0x%X)",
                        id, eventMask);
    // must reside on disk or inside our plugin
    if ((eventMask & (MENU_EVENT_DISK | MENU_EVENT_THIS_PLUGIN_ARCH)) == 0)
        return 0;

    // when already inside our archive, everything stays enabled
    if (eventMask & MENU_EVENT_THIS_PLUGIN_ARCH)
        return MENU_ITEM_STATE_ENABLED;

    // use the selected files or the file under focus
    const CFileData* file = NULL;
    BOOL isDir;
    if ((eventMask & MENU_EVENT_FILES_SELECTED) == 0)
    {
        if ((eventMask & MENU_EVENT_FILE_FOCUSED) == 0)
            return 0;
        file = SalamanderGeneral->GetPanelFocusedItem(PANEL_SOURCE, &isDir); // nothing is selected -> enumeration fails
    }

    BOOL ret = TRUE;
    int count = 0;

    int index = 0;
    if (file == NULL)
        file = SalamanderGeneral->GetPanelSelectedItem(PANEL_SOURCE, &index, &isDir);
    while (file != NULL && ret)
    {
        if (SalamanderGeneral->IsArchiveHandledByThisPlugin(file->Name))
            count++;
        else
            ret = FALSE;
        file = SalamanderGeneral->GetPanelSelectedItem(PANEL_SOURCE, &index, &isDir);
    }

    return (ret && count > 0) ? MENU_ITEM_STATE_ENABLED : 0; // all selected files are handled by this plugin
}

BOOL CPluginInterfaceForMenuExt::ExecuteMenuItem(CSalamanderForOperationsAbstract* salamander, HWND parent,
                                                 int id, DWORD eventMask)
{
    CALL_STACK_MESSAGE3("CPluginInterfaceForMenuExt::ExecuteMenuItem(, , %d, 0x%X)", id,
                        eventMask);

    char zipFile[MAX_PATH];
    char* fileName;
    char* arch;
    BOOL selFiles = FALSE;
    int index = 0;
    BOOL ok = TRUE;

    if (!SalamanderGeneral->GetPanelPath(PANEL_SOURCE, zipFile, MAX_PATH, NULL, &arch))
        return FALSE;

    if (!arch)
    {
        SalamanderGeneral->SalPathAddBackslash(zipFile, MAX_PATH);
        fileName = zipFile + lstrlen(zipFile);
        selFiles = eventMask & MENU_EVENT_FILES_SELECTED;
    }

    BOOL changesReported = FALSE; // helper flag — TRUE once a path change was already reported
    do
    {
        if (arch)
        {
            *arch = NULL;
        }
        else
        {
            const CFileData* fileData;
            if (selFiles)
                fileData = SalamanderGeneral->GetPanelSelectedItem(PANEL_SOURCE, &index, NULL);
            else
                fileData = SalamanderGeneral->GetPanelFocusedItem(PANEL_SOURCE, NULL);
            if (!fileData)
                break; // end of enumeration, or an error in the case of GetFocusedItem
            lstrcpy(fileName, fileData->Name);
            DWORD attr = SalamanderGeneral->SalGetFileAttributes(zipFile);
            if (attr != 0xFFFFFFFF && attr & FILE_ATTRIBUTE_DIRECTORY)
                continue;
        }

        if (!ok && SalamanderGeneral->ShowMessageBox(LoadStr(IDS_CONTINUE), LoadStr(IDS_PLUGINNAME),
                                                     MSGBOX_QUESTION) != IDYES)
            return FALSE;
        ok = TRUE;

        switch (id)
        {
        case MID_COMMENT:
        {
            SalamanderGeneral->SetUserWorkedOnPanelPath(PANEL_SOURCE); // treat this command as work on the path (shows up in Alt+F12)

            CZipPack pack(zipFile, "", salamander);

            if (pack.ErrorID || pack.CommentArchive())
            {
                if (pack.ErrorID != IDS_NODISPLAY)
                    SalamanderGeneral->ShowMessageBox(LoadStr(pack.ErrorID),
                                                      LoadStr(IDS_PLUGINNAME), MSGBOX_ERROR);
                ok = FALSE;
            }
            if (pack.UserBreak)
                ok = FALSE;
            break;
        }

        case MID_CREATESFX:
        {
            SalamanderGeneral->SetUserWorkedOnPanelPath(PANEL_SOURCE); // treat this command as work on the path (shows up in Alt+F12)

            CZipPack pack(zipFile, "", salamander);

            if (pack.ErrorID || pack.CreateSFX())
            {
                if (pack.ErrorID != IDS_NODISPLAY)
                    SalamanderGeneral->ShowMessageBox(LoadStr(pack.ErrorID),
                                                      LoadStr(IDS_PLUGINNAME), MSGBOX_ERROR);
                ok = FALSE;
            }
            if (pack.UserBreak)
                ok = FALSE;
            break;
        }

            //case MID_REPAIR:break;

        case MID_TEST:
        {
            SalamanderGeneral->SetUserWorkedOnPanelPath(PANEL_SOURCE); // treat this command as work on the path (shows up in Alt+F12)

            CZipUnpack unpack(zipFile, "", salamander, NULL);

            unpack.Test = true;
            unpack.AllFilesOK = TRUE;
            if (unpack.ErrorID || unpack.UnpackWholeArchive("*.*", ""))
            {
                if (unpack.ErrorID != IDS_NODISPLAY)
                    SalamanderGeneral->ShowMessageBox(LoadStr(unpack.ErrorID),
                                                      LoadStr(IDS_PLUGINNAME), MSGBOX_ERROR);
                ok = FALSE;
            }
            if (unpack.UserBreak)
                ok = FALSE;
            if (ok)
            {
                char buf[1024];
                sprintf(buf, unpack.AllFilesOK ? LoadStr(IDS_TESTOK) : LoadStr(IDS_TESTKO), zipFile);
                SalamanderGeneral->ShowMessageBox(buf, LoadStr(IDS_PLUGINNAME), MSGBOX_INFO);
            }
            break;
        }
        }

        if (id == MID_COMMENT || id == MID_CREATESFX || id == MID_REPAIR) // when the operation may have modified the path
        {
            if (!changesReported) // path changed and has not yet been reported -> report it
            {
                changesReported = TRUE;
                // notify the path containing the modified PAK files (notification happens after leaving
                // the plugin code — once this method returns)
                char zipFileDir[MAX_PATH];
                strcpy(zipFileDir, zipFile);
                SalamanderGeneral->CutDirectory(zipFileDir); // must succeed because the file exists
                SalamanderGeneral->PostChangeOnPathNotification(zipFileDir, FALSE);
            }
        }
    } while (selFiles); // keep looping until GetSelectedItem returns NULL

    return TRUE;
}

BOOL CPluginInterfaceForMenuExt::HelpForMenuItem(HWND parent, int id)
{
    CALL_STACK_MESSAGE2("CPluginInterfaceForMenuExt::HelpForMenuItem(, %d)", id);
    int helpID = 0;
    switch (id)
    {
    case MID_COMMENT:
        helpID = IDH_COMMENT;
        break;
    case MID_CREATESFX:
        helpID = IDH_CREATESFX;
        break;
    case MID_TEST:
        helpID = IDH_TEST;
        break;
    }
    if (helpID != 0)
        SalamanderGeneral->OpenHtmlHelp(parent, HHCDisplayContext, helpID, FALSE);
    return helpID != 0;
}

//
// ****************************************************************************
// CPluginDataInterface
//

void CPluginDataInterface::ReleasePluginData(CFileData& file, BOOL isDir)
{
    // file.PluginData is NULL for folders that do not have extra items in the archive - see GetFileDataForUpDir & GetFileDataForNewDir
    delete (CZIPFileData*)file.PluginData; // However, delete NULL is perfectly OK
}

// Callback called by Salamander to obtain custom column text - see spl_com.h / FColumnGetText
// Global variables - pointers to global variables used by Salamander
static const CFileData** TransferFileData = NULL;
static int* TransferIsDir = NULL;
static char* TransferBuffer = NULL;
static int* TransferLen = NULL;
static DWORD* TransferRowData = NULL;
static CPluginDataInterfaceAbstract** TransferPluginDataIface = NULL;
static DWORD* TransferActCustomData = NULL;

static void WINAPI GetPackedSizeText()
{
    if (*TransferIsDir)
    {
        *TransferLen = 0;
    }
    else
    {
        CZIPFileData* zipFileData = (CZIPFileData*)(*TransferFileData)->PluginData;
        if (zipFileData->PackedSize != 0)
        {
            SalamanderGeneral->NumberToStr(TransferBuffer, CQuadWord().SetUI64(zipFileData->PackedSize));
            *TransferLen = (int)_tcslen(TransferBuffer);
        }
        else
        {
            *TransferLen = 0;
        }
    }
}

void WINAPI
CPluginDataInterface::SetupView(BOOL leftPanel, CSalamanderViewAbstract* view, const char* archivePath,
                                const CFileData* upperDir)
{
    view->GetTransferVariables(TransferFileData, TransferIsDir, TransferBuffer, TransferLen, TransferRowData,
                               TransferPluginDataIface, TransferActCustomData);

    // Special columns added only in Detailed mode
    if (view->GetViewMode() == VIEW_MODE_DETAILED)
    {
        CColumn column;
        if (Config.ListInfoPackedSize)
        {
            // We add Packed Size just after the Size column; or at the end in case of failure
            int sizeIndex = view->GetColumnsCount();
            int i;
            for (i = 0; i < sizeIndex; i++)
                if (view->GetColumn(i)->ID == COLUMN_ID_SIZE)
                {
                    sizeIndex = i + 1;
                    break;
                }

            _tcscpy(column.Name, LoadStr(IDS_LISTINFO_PAKEDSIZE));
            _tcscpy(column.Description, LoadStr(IDS_LISTINFO_PAKEDSIZE_DESC));
            column.GetText = GetPackedSizeText;
            column.SupportSorting = 0;
            column.LeftAlignment = 0;
            column.ID = COLUMN_ID_CUSTOM;
            column.CustomData = 0;
            column.Width = leftPanel ? LOWORD(Config.ColumnPackedSizeWidth) : HIWORD(Config.ColumnPackedSizeWidth);
            column.FixedWidth = leftPanel ? LOWORD(Config.ColumnPackedSizeFixedWidth) : HIWORD(Config.ColumnPackedSizeFixedWidth);
            view->InsertColumn(sizeIndex, &column);
        }
    }
}

void CPluginDataInterface::ColumnFixedWidthShouldChange(BOOL leftPanel, const CColumn* column, int newFixedWidth)
{
    if (column->CustomData == 0)
    {
        if (leftPanel)
            Config.ColumnPackedSizeFixedWidth = MAKELONG(newFixedWidth, HIWORD(Config.ColumnPackedSizeFixedWidth));
        else
            Config.ColumnPackedSizeFixedWidth = MAKELONG(LOWORD(Config.ColumnPackedSizeFixedWidth), newFixedWidth);
    }
    if (newFixedWidth)
        ColumnWidthWasChanged(leftPanel, column, column->Width);
}

void CPluginDataInterface::ColumnWidthWasChanged(BOOL leftPanel, const CColumn* column, int newWidth)
{
    if (column->CustomData == 0)
    {
        if (leftPanel)
            Config.ColumnPackedSizeWidth = MAKELONG(newWidth, HIWORD(Config.ColumnPackedSizeWidth));
        else
            Config.ColumnPackedSizeWidth = MAKELONG(LOWORD(Config.ColumnPackedSizeWidth), newWidth);
    }
}

//
// ****************************************************************************
// CPluginInterfaceForArchiver
//

BOOL CPluginInterfaceForArchiver::ListArchive(CSalamanderForOperationsAbstract* salamander,
                                              const char* fileName,
                                              CSalamanderDirectoryAbstract* dir,
                                              CPluginDataInterfaceAbstract*& pluginData)
{
    CALL_STACK_MESSAGE2("CPluginInterfaceForArchiver::ListArchive(, %s, ,)", fileName);

    CZipList list(fileName, salamander);

    BOOL haveFiles;
    if (list.ErrorID || list.ListArchive(dir, haveFiles))
    {
        if (list.ErrorID != IDS_NODISPLAY)
        {
            SalamanderGeneral->ShowMessageBox(LoadStr(list.ErrorID),
                                              LoadStr(IDS_PLUGINNAME), MSGBOX_ERROR);
        }
        if (!haveFiles)
            return FALSE;
    }
    pluginData = new CPluginDataInterface();
    return TRUE;
}

BOOL CPluginInterfaceForArchiver::UnpackArchive(CSalamanderForOperationsAbstract* salamander, const char* fileName,
                                                CPluginDataInterfaceAbstract* pluginData, const char* targetDir,
                                                const char* archiveRoot, SalEnumSelection next, void* nextParam)
{
    CALL_STACK_MESSAGE4("CPluginInterfaceForArchiver::UnpackArchive(, %s, , %s, %s, ,)", fileName, targetDir, archiveRoot);

    CRT_MEM_CHECKPOINT

    {
        const char* arcRoot = archiveRoot ? archiveRoot : "";
        if (*arcRoot == '\\')
            arcRoot++;
        CZipUnpack unpack(fileName, arcRoot, salamander, NULL);

        if (unpack.ErrorID || unpack.UnpackArchive(targetDir, next, nextParam))
        {
            if (unpack.ErrorID != IDS_NODISPLAY)
                SalamanderGeneral->ShowMessageBox(LoadStr(unpack.ErrorID), LoadStr(IDS_PLUGINNAME), MSGBOX_ERROR);
            if (unpack.Fatal)
                return TRUE;
            else
                return FALSE;
        }
        if (unpack.UserBreak)
            return FALSE;
    }

    CRT_MEM_DUMP_ALL_OBJECTS_SINCE

    return TRUE;
}

BOOL CPluginInterfaceForArchiver::UnpackOneFile(CSalamanderForOperationsAbstract* salamander,
                                                const char* fileName, CPluginDataInterfaceAbstract* pluginData,
                                                const char* nameInArchive, const CFileData* fileData,
                                                const char* targetDir, const char* newFileName,
                                                BOOL* renamingNotSupported)
{
    CALL_STACK_MESSAGE4("CPluginInterfaceForArchiver::UnpackOneFile(, %s, , %s, , %s, ,)", fileName,
                        nameInArchive, targetDir);

    CRT_MEM_CHECKPOINT

    {
        /*    if (newFileName != NULL)
    {
      *renamingNotSupported = TRUE;
      return FALSE;
    }*/

        CZipUnpack unpack(fileName, "", salamander, NULL);

        if (unpack.ErrorID || unpack.UnpackOneFile(nameInArchive, fileData, targetDir, newFileName))
        {
            if (unpack.ErrorID != IDS_NODISPLAY)
                SalamanderGeneral->ShowMessageBox(LoadStr(unpack.ErrorID),
                                                  LoadStr(IDS_PLUGINNAME), MSGBOX_ERROR);
            return FALSE;
        }
        if (unpack.UserBreak)
            return FALSE;
    }
    /*_CrtMemCheckpoint(&st2);
  _CrtMemDifference(&stdiff, &st1, &st2);
  _CrtMemDumpStatistics(&st1);
  _CrtMemDumpStatistics(&st2);
  _CrtMemDumpStatistics(&stdiff);*/
    CRT_MEM_DUMP_ALL_OBJECTS_SINCE

    return TRUE;
}

BOOL CPluginInterfaceForArchiver::PackToArchive(CSalamanderForOperationsAbstract* salamander, const char* fileName,
                                                const char* archiveRoot, BOOL move, const char* sourcePath,
                                                SalEnumSelection2 next, void* nextParam)
{
    CALL_STACK_MESSAGE5("CPluginInterfaceForArchiver::PackToArchive(, %s, %s, %d, %s, ,)", fileName,
                        archiveRoot, move, sourcePath);

    CRT_MEM_CHECKPOINT

    {
        const char* arcRoot = archiveRoot ? archiveRoot : "";
        if (*arcRoot == '\\')
            arcRoot++;
        CZipPack pack(fileName, arcRoot, salamander);

        if (pack.ErrorID || pack.PackToArchive(move, sourcePath, next, nextParam))
        {
            if (pack.ErrorID != IDS_NODISPLAY)
                SalamanderGeneral->ShowMessageBox(LoadStr(pack.ErrorID),
                                                  LoadStr(IDS_PLUGINNAME), MSGBOX_ERROR);
            if (!pack.RecoverOK)
                SalamanderGeneral->ShowMessageBox(LoadStr(IDS_ERRRECOVER),
                                                  LoadStr(IDS_PLUGINNAME), MSGBOX_ERROR);
            if (pack.Fatal)
                return TRUE;
            else
                return FALSE;
        }
        if (pack.UserBreak)
            return FALSE;
    }

    CRT_MEM_DUMP_ALL_OBJECTS_SINCE

    return TRUE;
}

BOOL CPluginInterfaceForArchiver::DeleteFromArchive(CSalamanderForOperationsAbstract* salamander, const char* fileName,
                                                    CPluginDataInterfaceAbstract* pluginData, const char* archiveRoot,
                                                    SalEnumSelection next, void* nextParam)
{
    CALL_STACK_MESSAGE3("CPluginInterfaceForArchiver::DeleteFromArchive(, %s, , %s, ,)", fileName, archiveRoot);

    CRT_MEM_CHECKPOINT

    {
        const char* arcRoot = archiveRoot ? archiveRoot : "";
        if (*arcRoot == '\\')
            arcRoot++;
        CZipPack pack(fileName, arcRoot, salamander);

        if (pack.ErrorID || pack.DeleteFromArchive(next, nextParam))
        {
            if (pack.ErrorID != IDS_NODISPLAY)
                SalamanderGeneral->ShowMessageBox(LoadStr(pack.ErrorID),
                                                  LoadStr(IDS_PLUGINNAME), MSGBOX_ERROR);
            if (!pack.RecoverOK)
                SalamanderGeneral->ShowMessageBox(LoadStr(IDS_ERRRECOVER),
                                                  LoadStr(IDS_PLUGINNAME), MSGBOX_ERROR);

            if (pack.Fatal)
                return TRUE;
            else
                return FALSE;
        }
        if (pack.UserBreak)
            return FALSE;
    }

    CRT_MEM_DUMP_ALL_OBJECTS_SINCE

    return TRUE;
}

void QuickSortArcVolumes(TIndirectArray2<char>* arcVolumes, int left, int right)
{
    int i = left, j = right;
    const char* pivot = (*arcVolumes)[(i + j) / 2];

    do
    {
        while (strcmp((*arcVolumes)[i], pivot) < 0 && i < right)
            i++;
        while (strcmp(pivot, (*arcVolumes)[j]) < 0 && j > left)
            j--;

        if (i <= j)
        {
            char* swap = (*arcVolumes)[i];
            (*arcVolumes)[i] = (*arcVolumes)[j];
            (*arcVolumes)[j] = swap;
            i++;
            j--;
        }
    } while (i <= j);

    if (left < j)
        QuickSortArcVolumes(arcVolumes, left, j);
    if (i < right)
        QuickSortArcVolumes(arcVolumes, i, right);
}

BOOL CPluginInterfaceForArchiver::UnpackWholeArchive(CSalamanderForOperationsAbstract* salamander, const char* fileName,
                                                     const char* mask, const char* targetDir, BOOL delArchiveWhenDone,
                                                     CDynamicString* archiveVolumes)
{
    CALL_STACK_MESSAGE5("CPluginInterfaceForArchiver::UnpackWholeArchive(, %s, %s, %s, %d,)",
                        fileName, mask, targetDir, delArchiveWhenDone);

    CRT_MEM_CHECKPOINT

    {
        TIndirectArray2<char> arcVolumes(100, TRUE);
        CZipUnpack unpack(fileName, "", salamander, delArchiveWhenDone ? &arcVolumes : NULL);

        if (unpack.ErrorID || unpack.UnpackWholeArchive(mask, targetDir))
        {
            if (unpack.ErrorID != IDS_NODISPLAY)
                SalamanderGeneral->ShowMessageBox(LoadStr(unpack.ErrorID),
                                                  LoadStr(IDS_PLUGINNAME), MSGBOX_ERROR);
            /*    // Original purpose unclear; disabled because with a fatal error and 'delArchiveWhenDone'==TRUE, the archive would be deleted, which is unacceptable.
                  if (unpack.Fatal)
                    return TRUE;
                  else
            */
            return FALSE;
        }
        if (unpack.UserBreak)
            return FALSE;
        if (delArchiveWhenDone) // move unique volumes from 'arcVolumes' to 'archiveVolumes' (arcVolumes may contain duplicates)
        {
            if (arcVolumes.Count > 1)
                QuickSortArcVolumes(&arcVolumes, 0, arcVolumes.Count - 1);
            char* lastVolume = NULL;
            for (int i = 0; i < arcVolumes.Count; i++)
            {
                if (lastVolume == NULL || strcmp(lastVolume, arcVolumes[i]) != 0)
                {
                    lastVolume = arcVolumes[i];
                    archiveVolumes->Add(lastVolume, -2);
                }
            }
        }
    }

    CRT_MEM_DUMP_ALL_OBJECTS_SINCE

    return TRUE;
}

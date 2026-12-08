// SPDX-FileCopyrightText: 2023 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "precomp.h"
#include <assert.h>
#include "dbg.h"

#include "Common/MyInitGuid.h"

#include "7zip.h"
#include "7zclient.h"
#include "open.h"
#include "7zthreads.h"
#include "dialogs.h" // PASSWORD_LEN shared with WM_7ZIP_PASSWORD and CEnterPasswordDialog
#include "FStreams.h"
#include "mutation_metadata.h"
#include "mutation_publication.h"
#include "mutation_original.h"
#include "../../common/win32_long_path.h"
#include "../../common/legacy_archive_panel_path.h"
#include <map>
#include <string>

#include "7zip.rh"
#include "7zip.rh2"
#include "lang\lang.rh"

// ****************************************************************************
//
// C7zClient
//

#ifndef _UNICODE
bool g_IsNT = false;
#endif

HINSTANCE g_hInstance;

// {23170F69-40C1-278A-1000-000110070000}

//DEFINE_GUID(CLSID_CFormat7z,
//  0x23170F69, 0x40C1, 0x278A, 0x10, 0x00, 0x00, 0x01, 0x10, 0x07, 0x00, 0x00);
const CLSID CLSID_CFormat7z = {0x23170F69, 0x40C1, 0x278A, {0x10, 0x00, 0x00, 0x01, 0x10, 0x07, 0x00, 0x00}};
//const CLSID CLSID_CFormatZIP = {0x23170F69, 0x40C1, 0x278A, {0x10, 0x00, 0x00, 0x01, 0x10, 0x01, 0x00, 0x00}};

/*
char *C7zClient::CItemData::GetMethodStr() {
  static char name[64];

  switch (Method) {
    case mUnknown: strcpy(name, "Unknown"); break;
    case mNone:    strcpy(name, "None"); break;
    case mCopy:    strcpy(name, "Copy"); break;
    case mLZMA:    strcpy(name, "LZMA"); break;
    case mBCJ:     strcpy(name, "BJC"); break;
    case mBCJ2:    strcpy(name, "BJC2"); break;
    case mPPMD:    strcpy(name, "PPMD"); break;
    case mDeflate: strcpy(name, "Deflete"); break;
    case mBZip2:   strcpy(name, "BZip2"); break;
    default:       strcpy(name, "Unknown"); break;
  }

  return name;
}
*/

C7zClient::CItemData::CItemData()
{
    Idx = 0;
    Encrypted = FALSE;
    PackedSize = 0;
    Method = NULL;
    LegacyPathExact = FALSE;
}

C7zClient::CItemData::~CItemData()
{
    delete[] Method;
}

void C7zClient::CItemData::SetMethod(const char* method)
{
    // Allocate before releasing the previous value. A throwing new must
    // not leave Method dangling for the destructor.
    char* replacement = new char[strlen(method) + 1];
    if (replacement == NULL)
        throw std::bad_alloc();
    strcpy(replacement, method);
    delete[] Method;
    Method = replacement;
}

///////////////////////////////////////////////////////////////////////////////////////////////////

C7zClient::C7zClient()
{
}

C7zClient::~C7zClient()
{
}

BOOL C7zClient::CreateObject(const GUID* interfaceID, void** object)
{
    TCHAR dllPath[MAX_PATH];
    if (!GetModuleFileName(DLLInstance, dllPath, MAX_PATH))
        return FALSE;
    lstrcpy(_tcsrchr(dllPath, '\\') + 1, _T("7za.dll"));

    if (!Load(dllPath))
        return Error(IDS_CANT_LOAD_LIBRARY);

    TCreateObjectFunc createObjectFunc = (TCreateObjectFunc)GetProc("CreateObject");
    if (createObjectFunc == 0)
        return Error(IDS_CANT_GET_CRATEOBJECT);

    if (createObjectFunc(&CLSID_CFormat7z, interfaceID, object) != S_OK)
    {
        Free();
        return Error(IDS_CANT_GET_CLASS_OBJECT);
    }

    return TRUE;
}

BOOL C7zClient::OpenArchive(const char* fileName, IInArchive** archive, UString& password, BOOL quiet,
                            Salamander::ArchiveMutationOriginal* mutationOriginal)
{
    CMyComPtr<IInArchive> a;
    if (!CreateObject(&IID_IInArchive, (void**)&a))
        return FALSE;

    CRetryableInFileStream* fileSpec = new CRetryableInFileStream(NULL);
    CMyComPtr<IInStream> file = fileSpec;

    if (mutationOriginal)
    {
        HANDLE reader = INVALID_HANDLE_VALUE;
        const DWORD error = mutationOriginal->DuplicateForReader(reader);
        if (error != ERROR_SUCCESS)
            return SysError(IDS_CANT_OPEN_ARCHIVE, error, quiet, fileName);
        if (!fileSpec->File.AttachOwnedHandle(reader))
        {
            CloseHandle(reader);
            return SysError(IDS_CANT_OPEN_ARCHIVE, ERROR_INVALID_HANDLE, quiet, fileName);
        }
    }
    else if (!fileSpec->Open(fileName))
        return Error(IDS_CANT_OPEN_ARCHIVE, quiet, fileName);

    CArchiveOpenCallbackImp* openCallbackSpec = new CArchiveOpenCallbackImp(password);
    CMyComPtr<IArchiveOpenCallback> openCallback(openCallbackSpec);

    HRESULT ret = a->Open(file, 0, openCallback);
    if (E_ABORT == ret)
    {
        // E_ABORT returned on Canceled Password dialog
        return FALSE;
    }
    if (S_OK != ret)
        return Error(password.IsEmpty() ? IDS_UNSUPPORTED_ARCHIVE : IDS_CANT_OPEN_ARCHIVE_PWD, quiet, fileName);

    *archive = a.Detach();

    return TRUE;
}

namespace
{
// Keep the original short-path listing unchanged. The extension is
// negotiated only for a complete, unambiguous ASCII namespace and only
// when there is a path that needs it. Never manufacture an ANSI alias.
bool CanListExtendedAsciiArchive(IInArchive* archive, UINT32 count, const char* fileName)
{
    const auto limit = Salamander::ExtendedAsciiArchiveMemberLimit(strlen(fileName));
    if (limit <= MAX_PATH - 5)
        return false;
    try
    {
        bool needsExtension = false;
        for (UINT32 i = 0; i < count; ++i)
        {
            NWindows::NCOM::CPropVariant prop;
            if (archive->GetProperty(i, kpidPath, &prop) != S_OK)
                return false;
            if (prop.vt == VT_BSTR && prop.bstrVal && SysStringLen(prop.bstrVal) > MAX_PATH - 5)
            {
                needsExtension = true;
                break;
            }
        }
        if (!needsExtension)
            return false;

        // Compare every path prefix using ASCII case folding, so the
        // legacy case-insensitive directory tree cannot merge distinct
        // original directory identities. Exact duplicates retain the
        // existing legacy member/row semantics.
        std::map<std::string, std::string> prefixes;
        for (UINT32 i = 0; i < count; ++i)
        {
            NWindows::NCOM::CPropVariant prop;
            if (archive->GetProperty(i, kpidPath, &prop) != S_OK ||
                prop.vt != VT_BSTR || !prop.bstrVal)
                return false;
            const auto length = SysStringLen(prop.bstrVal);
            if (!length || length > limit || wcslen(prop.bstrVal) != length)
                return false;
            std::string exact;
            exact.reserve(length);
            for (UINT32 k = 0; k < length; ++k)
            {
                const WCHAR c = prop.bstrVal[k];
                if (c < 0x20 || c > 0x7e)
                    return false;
                exact += static_cast<char>(c);
            }
            if (exact.front() == '\\' ||
                !Salamander::IsExtendedAsciiArchivePath(exact.c_str(), limit))
                return false;

            std::string folded(exact);
            for (auto& c : folded)
                if (c >= 'A' && c <= 'Z')
                    c = static_cast<char>(c - 'A' + 'a');
            for (std::size_t end = 0; end < exact.size();)
            {
                end = exact.find('\\', end);
                if (end == std::string::npos)
                    end = exact.size();
                const auto prefix = exact.substr(0, end);
                const auto insertion = prefixes.emplace(folded.substr(0, end), prefix);
                if (!insertion.second && insertion.first->second != prefix)
                    return false;
                if (end == exact.size())
                    break;
                ++end;
            }
        }
        return true;
    }
    catch (...)
    {
        return false; // no extended namespace on incomplete validation
    }
}
} // namespace

// Called only by the explicitly negotiated V2 host. Read the names
// from the already-open archive; no duplicate password prompt or fallback
// after an incomplete W listing. Keep representable short paths and the
// validated ASCII long-path route on the original code path.
BOOL C7zClient::ListPanelOrLegacy(const char* archivePath, CSalamanderDirectoryAbstract* dir,
                                  SalamanderSdk::UnicodeArchivePanelMemberSinkV1 sink, void* context,
                                  CPluginDataInterface*& pluginData, BOOL& useWide)
{
    useWide = FALSE;
    SetLastError(ERROR_INVALID_PARAMETER);
    if (!archivePath || !*archivePath || !dir || !sink || !pluginData)
        return FALSE;
    try
    {
        CMyComPtr<IInArchive> archive;
        if (!OpenArchive(archivePath, &archive, pluginData->Password))
            return FALSE;
        UINT32 count = 0;
        if (archive->GetNumberOfItems(&count) != S_OK)
            return Error(IDS_ERROR);
        const bool extended = CanListExtendedAsciiArchive(archive, count, archivePath);
        for (UINT32 i = 0; i < count; ++i)
        {
            NWindows::NCOM::CPropVariant prop;
            if (archive->GetProperty(i, kpidPath, &prop) != S_OK ||
                (prop.vt != VT_EMPTY && prop.vt != VT_BSTR))
                return Error(IDS_ERROR);
            if (prop.vt == VT_EMPTY || !prop.bstrVal || !*prop.bstrVal)
                continue; // existing unnamed-stream fallback
            if (wcslen(prop.bstrVal) != SysStringLen(prop.bstrVal))
                return Error(IDS_ERROR);
            UString original;
            original.SetFromBstr(prop.bstrVal);
            const CSysString ansi = GetAnsiString(original);
            const UString roundTrip = GetUnicodeString(ansi);
            if (wcscmp(original.Ptr(), roundTrip.Ptr()) != 0 ||
                (!extended && ansi.Len() > MAX_PATH - 5))
            {
                useWide = TRUE;
                break;
            }
        }
        if (!useWide)
            return ListOpenedLegacyArchive(archive, count, archivePath, dir, pluginData, FALSE, TRUE);

        pluginData->OwnsWidePanelItems = TRUE;
        const UString nativeArchive = GetUnicodeString(archivePath);
        const WCHAR* archiveName = wcsrchr(nativeArchive.Ptr(), L'\\');
        archiveName = archiveName ? archiveName + 1 : nativeArchive.Ptr();
        return ListOpenedPanelW(archive, count, archiveName, sink, context);
    }
    catch (const std::bad_alloc&)
    {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return FALSE;
    }
    catch (...)
    {
        SetLastError(ERROR_INVALID_DATA);
        return FALSE;
    }
}

BOOL C7zClient::ListArchive(const char* fileName, CSalamanderDirectoryAbstract* dir, CPluginDataInterface*& pluginData, UString& password,
                            BOOL requireComplete, BOOL allowExtendedPanelPaths)
{
    CMyComPtr<IInArchive> inArchive;

    if (!OpenArchive(fileName, &inArchive, password))
        return FALSE;

    UINT32 numItems = 0;
    if (inArchive->GetNumberOfItems(&numItems) != S_OK)
        return Error(IDS_ERROR);
    return ListOpenedLegacyArchive(inArchive, numItems, fileName, dir, pluginData,
                                  requireComplete, allowExtendedPanelPaths);
}

BOOL C7zClient::ListOpenedLegacyArchive(IInArchive* inArchive, UINT32 numItems, const char* fileName,
                                       CSalamanderDirectoryAbstract* dir, CPluginDataInterface*& pluginData,
                                       BOOL requireComplete, BOOL allowExtendedPanelPaths)
{
    const bool extended = allowExtendedPanelPaths && !requireComplete && dir &&
                          CanListExtendedAsciiArchive(inArchive, numItems, fileName);
    if (extended)
        dir->SetFlags(SALDIRFLAG_EXTENDEDASCIIARCHIVE);

    UINT32 i;
    BOOL reportTooLongPathErr = TRUE;
    // Get the path-less archive file name
    LPCTSTR archiveName = _tcsrchr(fileName, '\\');
    if (archiveName)
        archiveName++;
    else
        archiveName = fileName;
    for (i = 0; i < numItems; i++)
    {
        bool skippedLongPath = false;
        if (!AddFileDir(inArchive, i, dir, pluginData, &reportTooLongPathErr,
                        archiveName, requireComplete || extended, skippedLongPath) &&
            (!skippedLongPath || requireComplete || extended))
        {
            // Retain the historical partial view only for the explicit
            // legacy long-path rejection. Engine/metadata/ownership errors
            // must not be reported as a successful (possibly empty) listing.
            // Never authorize deletion from an incomplete enumeration.
            if (dir != NULL)
                dir->Clear(pluginData);
            return FALSE;
        }
    }

    return TRUE;
}

namespace
{
// Keep the W archive input stream independent of the bundled library's
// narrow FString build. The handler retains the COM stream as before.
// This adapter opens ordinary absolute drive/UNC file paths read-only.
class CWideArchiveInStream : public IInStream,
                             public IStreamGetSize,
                             public CMyUnknownImp
{
    HANDLE Handle = INVALID_HANDLE_VALUE;

    static HRESULT FileError()
    {
        const DWORD error = GetLastError();
        return error ? HRESULT_FROM_WIN32(error) : E_FAIL;
    }

public:
    MY_UNKNOWN_IMP3(IInStream, ISequentialInStream, IStreamGetSize)

    ~CWideArchiveInStream()
    {
        if (Handle != INVALID_HANDLE_VALUE)
        {
            const DWORD error = GetLastError();
            HANDLES(CloseHandle(Handle));
            SetLastError(error);
        }
    }

    bool Open(const WCHAR* path)
    {
        std::wstring extended;
        DWORD error = ERROR_SUCCESS;
        if (!Salamander::TryMakeExtendedLengthPath(path, extended, error))
        {
            SetLastError(error);
            return false;
        }
        Handle = CreateFileW(extended.c_str(), GENERIC_READ, FILE_SHARE_READ,
                             NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (Handle == INVALID_HANDLE_VALUE)
            return false;
        HANDLES_ADD(__htFile, __hoCreateFile, Handle);
        return true;
    }

    STDMETHOD(Read)(void* data, UInt32 size, UInt32* processedSize)
    {
        if (processedSize)
            *processedSize = 0;
        if (size == 0)
            return S_OK;
        if (!data)
            return E_POINTER;

        // A partial read is explicitly allowed by ISequentialInStream.
        // Bound each Win32 request, including requests from the handler
        // above the historical large-ReadFile limits.
        const DWORD chunk = size > (4u * 1024u * 1024u) ? (4u * 1024u * 1024u) : size;
        DWORD read = 0;
        if (!ReadFile(Handle, data, chunk, &read, NULL))
            return FileError();
        if (processedSize)
            *processedSize = read;
        return S_OK;
    }

    STDMETHOD(Seek)(Int64 offset, UInt32 seekOrigin, UInt64* newPosition)
    {
        if (seekOrigin != FILE_BEGIN && seekOrigin != FILE_CURRENT && seekOrigin != FILE_END)
            return STG_E_INVALIDFUNCTION;
        LARGE_INTEGER distance, position;
        distance.QuadPart = offset;
        if (!SetFilePointerEx(Handle, distance, &position, seekOrigin))
            return FileError();
        if (newPosition)
            *newPosition = static_cast<UInt64>(position.QuadPart);
        return S_OK;
    }

    STDMETHOD(GetSize)(UInt64* size)
    {
        if (!size)
            return E_POINTER;
        LARGE_INTEGER length;
        if (!GetFileSizeEx(Handle, &length))
            return FileError();
        *size = static_cast<UInt64>(length.QuadPart);
        return S_OK;
    }
};
} // namespace

BOOL C7zClient::OpenArchiveW(const WCHAR* fileName, IInArchive** archive, UString& password)
{
    if (!archive || !fileName || !*fileName)
    {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }
    *archive = NULL;

    CMyComPtr<IInArchive> a;
    if (!CreateObject(&IID_IInArchive, (void**)&a))
        return FALSE;

    CWideArchiveInStream* fileSpec = new CWideArchiveInStream;
    CMyComPtr<IInStream> file = fileSpec;
    if (!fileSpec->Open(fileName))
        return FALSE;

    CArchiveOpenCallbackImp* callbackSpec = new CArchiveOpenCallbackImp(password);
    CMyComPtr<IArchiveOpenCallback> callback(callbackSpec);
    const HRESULT result = a->Open(file, 0, callback);
    if (result != S_OK)
    {
        // The W caller owns error presentation. Do not copy the potentially
        // long/Unicode path into a legacy ANSI printf diagnostic.
        SetLastError(result == E_ABORT ? ERROR_CANCELLED :
                     (HRESULT_FACILITY(result) == FACILITY_WIN32 ?
                      HRESULT_CODE(result) : ERROR_INVALID_DATA));
        return FALSE;
    }

    *archive = a.Detach();
    return TRUE;
}

namespace
{
// Both listing and extraction validation use the identical property reader.
BOOL ReadWideArchiveMember(IInArchive* archive, const WCHAR* archiveName, UINT32 i,
                           UString& path, SalamanderSdk::UnicodeArchiveMemberV1& item)
{
    NWindows::NCOM::CPropVariant prop;
    path = L"";
    if (archive->GetProperty(i, kpidPath, &prop) != S_OK ||
        (prop.vt != VT_BSTR && prop.vt != VT_EMPTY))
        return FALSE;
    if (prop.vt == VT_BSTR && prop.bstrVal != NULL)
    {
        if (wcslen(prop.bstrVal) != SysStringLen(prop.bstrVal))
            return FALSE;
        path.SetFromBstr(prop.bstrVal);
    }
    if (path.IsEmpty())
    {
        // Preserve the established unnamed-stream name fallback.
        // Multiple unnamed records cannot be addressed safely.
        if (i != 0)
            return FALSE;
        path = archiveName;
        const int dot = path.ReverseFind(L'.');
        if (dot >= 0)
            path.Delete(dot, path.Len() - dot);
        if (path.IsEmpty())
            return FALSE;
    }

    item = {};
    item.Size = static_cast<DWORD>(sizeof(item));
    item.Index = i;
    item.Path = path.Ptr();

    if (archive->GetProperty(i, kpidIsDir, &prop) != S_OK || prop.vt != VT_BOOL)
        return FALSE;
    item.IsDirectory = VARIANT_BOOLToBool(prop.boolVal);
    if (archive->GetProperty(i, kpidSize, &prop) != S_OK)
        return FALSE;
    if (item.IsDirectory && prop.vt == VT_EMPTY)
        item.UnpackedSize = 0;
    else if (!::ConvertPropVariantToUInt64(prop, item.UnpackedSize))
        return FALSE;
    if (archive->GetProperty(i, kpidPackSize, &prop) != S_OK)
        return FALSE;
    item.PackedSizeDefined = ::ConvertPropVariantToUInt64(prop, item.PackedSize);
    if (archive->GetProperty(i, kpidMTime, &prop) != S_OK ||
        (prop.vt != VT_FILETIME && prop.vt != VT_EMPTY))
        return FALSE;
    if (prop.vt == VT_FILETIME)
    {
        item.LastWriteDefined = TRUE;
        item.LastWrite = prop.filetime;
    }
    if (archive->GetProperty(i, kpidAttrib, &prop) != S_OK ||
        (prop.vt != VT_UI4 && prop.vt != VT_EMPTY))
        return FALSE;
    if (prop.vt == VT_UI4)
    {
        item.AttributesDefined = TRUE;
        item.Attributes = prop.ulVal;
    }
    if (archive->GetProperty(i, kpidEncrypted, &prop) != S_OK || prop.vt != VT_BOOL)
        return FALSE;
    item.IsEncrypted = VARIANT_BOOLToBool(prop.boolVal);
    if (archive->GetProperty(i, kpidIsAnti, &prop) != S_OK || prop.vt != VT_BOOL)
        return FALSE;
    item.IsAnti = VARIANT_BOOLToBool(prop.boolVal);

    return TRUE;
}

bool SameWideMember(const SalamanderSdk::UnicodeArchiveMemberV1& a,
                    const SalamanderSdk::UnicodeArchiveMemberV1& b)
{
    return a.Index == b.Index && wcscmp(a.Path, b.Path) == 0 &&
           a.UnpackedSize == b.UnpackedSize &&
           a.IsDirectory == b.IsDirectory && a.IsEncrypted == b.IsEncrypted && a.IsAnti == b.IsAnti &&
           a.PackedSizeDefined == b.PackedSizeDefined &&
           (!a.PackedSizeDefined || a.PackedSize == b.PackedSize) &&
           a.LastWriteDefined == b.LastWriteDefined &&
           (!a.LastWriteDefined || CompareFileTime(&a.LastWrite, &b.LastWrite) == 0) &&
           a.AttributesDefined == b.AttributesDefined &&
           (!a.AttributesDefined || a.Attributes == b.Attributes);
}

class CWideMemberOutputStream : public ISequentialOutStream, public CMyUnknownImp
{
    const SalamanderSdk::UnicodeArchiveOutputV1& Output;
    DWORD Index;
    UINT64 ExpectedSize;
    UINT64 Written = 0;
    bool Failed = false;

public:
    MY_UNKNOWN_IMP1(ISequentialOutStream)

    CWideMemberOutputStream(const SalamanderSdk::UnicodeArchiveOutputV1& output, DWORD index, UINT64 size)
        : Output(output), Index(index), ExpectedSize(size) {}

    bool Complete() const { return !Failed && Written == ExpectedSize; }

    STDMETHOD(Write)(const void* data, UInt32 size, UInt32* processedSize)
    {
        if (processedSize)
            *processedSize = 0;
        if (Failed || size > ExpectedSize - Written || (size && !data))
        {
            Failed = true;
            return E_FAIL;
        }
        try
        {
            if (size && Output.WriteMember(Output.Context, Index, data, size) != S_OK)
            {
                Failed = true;
                return E_ABORT;
            }
        }
        catch (...)
        {
            Failed = true;
            return E_ABORT;
        }
        Written += size;
        if (processedSize)
            *processedSize = size;
        return S_OK;
    }
};

class CWideArchiveExtractCallback : public IArchiveExtractCallback,
                                    public ICryptoGetTextPassword,
                                    public CMyUnknownImp
{
    typedef std::map<UINT32, UINT64> Selection;
    Selection Remaining;
    const SalamanderSdk::UnicodeArchiveOutputV1& Output;
    HWND ProgressWindow;
    UString& Password;
    CMyComPtr<ISequentialOutStream> Stream;
    CWideMemberOutputStream* StreamSpec = nullptr;
    UINT32 CurrentIndex = 0;
    bool Failed = false;

    HRESULT Fail()
    {
        Failed = true;
        return E_ABORT;
    }

public:
    MY_UNKNOWN_IMP1(ICryptoGetTextPassword)

    CWideArchiveExtractCallback(const Selection& selection,
                                const SalamanderSdk::UnicodeArchiveOutputV1& output,
                                HWND progressWindow, UString& password)
        : Remaining(selection), Output(output), ProgressWindow(progressWindow), Password(password) {}

    bool Complete() const { return !Failed && Remaining.empty() && StreamSpec == nullptr; }

    STDMETHOD(SetTotal)(UINT64 size)
    {
        CQuadWord total;
        total.Value = size;
        return static_cast<HRESULT>(SendMessage(ProgressWindow, WM_7ZIP, WM_7ZIP_SETTOTAL, (LPARAM)&total));
    }

    STDMETHOD(SetCompleted)(const UINT64* completed)
    {
        if (Failed)
            return E_ABORT;
        if (completed)
        {
            CQuadWord value;
            value.Value = *completed;
            if (SendMessage(ProgressWindow, WM_7ZIP, WM_7ZIP_PROGRESS, (LPARAM)&value) != S_OK)
                return Fail();
        }
        return S_OK;
    }

    STDMETHOD(GetStream)(UINT32 index, ISequentialOutStream** outStream, INT32 askMode)
    {
        if (!outStream)
            return Fail();
        *outStream = nullptr;
        if (Failed || StreamSpec)
            return Fail();
        const auto found = Remaining.find(index);
        // Solid archives may ask about unrelated records. Never emit them.
        if (askMode != NArchive::NExtract::NAskMode::kExtract)
            return S_OK;
        if (found == Remaining.end())
            return Fail();
        try
        {
            auto* stream = new CWideMemberOutputStream(Output, index, found->second);
            CMyComPtr<ISequentialOutStream> holder(stream);
            Stream = holder;
            StreamSpec = stream;
            CurrentIndex = index;
            *outStream = holder.Detach();
            return S_OK;
        }
        catch (...)
        {
            return Fail();
        }
    }

    STDMETHOD(PrepareOperation)(INT32 askMode)
    {
        if (Failed)
            return E_ABORT;
        if (askMode == NArchive::NExtract::NAskMode::kExtract && !StreamSpec)
            return Fail();
        return S_OK;
    }

    STDMETHOD(SetOperationResult)(INT32 result)
    {
        if (Failed)
            return E_ABORT;
        // A CRC or decoding failure, even in a solid dependency, is not
        // a successful selected extraction.
        if (result != NArchive::NExtract::NOperationResult::kOK)
            return Fail();
        if (!StreamSpec)
            return S_OK;
        if (!StreamSpec->Complete())
            return Fail();
        StreamSpec = nullptr;
        Stream.Release();
        try
        {
            if (Output.CompleteMember(Output.Context, CurrentIndex) != S_OK)
                return Fail();
        }
        catch (...)
        {
            return Fail();
        }
        Remaining.erase(CurrentIndex);
        return S_OK;
    }

    STDMETHOD(CryptoGetTextPassword)(BSTR* password)
    {
        if (!password)
            return Fail();
        *password = nullptr;
        try
        {
            if (Password.IsEmpty())
            {
                char pwd[PASSWORD_LEN] = {};
                if (SendMessage(ProgressWindow, WM_7ZIP, WM_7ZIP_PASSWORD, (LPARAM)pwd) != IDOK)
                    return Fail();
                Password = GetUnicodeString(AString(pwd));
                SecureZeroMemory(pwd, sizeof(pwd));
            }
            StringToBstr(Password, password);
            return *password ? S_OK : E_OUTOFMEMORY;
        }
        catch (...)
        {
            return Fail();
        }
    }
};
} // namespace

// Enumerate the original handler records, not the legacy CSalamanderDirectory
// tree. The sink owns the provisional snapshot and commits it only on TRUE.
BOOL C7zClient::ListMembersW(const WCHAR* archivePath, SalamanderSdk::UnicodeArchiveMemberSinkV1 sink, void* context)
{
    if (!archivePath || !*archivePath || !sink)
    {
        SetLastError(ERROR_INVALID_PARAMETER);
        return FALSE;
    }

    try
    {
        UString password;
        CMyComPtr<IInArchive> archive;
        if (!OpenArchiveW(archivePath, &archive, password))
            return FALSE;

        UINT32 count = 0;
        if (archive->GetNumberOfItems(&count) != S_OK)
            return Error(IDS_ERROR);

        const WCHAR* archiveName = wcsrchr(archivePath, L'\\');
        archiveName = archiveName ? archiveName + 1 : archivePath;
        for (UINT32 i = 0; i < count; ++i)
        {
            UString path;
            SalamanderSdk::UnicodeArchiveMemberV1 item{};
            if (!ReadWideArchiveMember(archive, archiveName, i, path, item))
                return Error(IDS_ERROR);

            if (!sink(context, &item))
            {
                SetLastError(ERROR_CANCELLED);
                return FALSE;
            }
        }
        return TRUE;
    }
    catch (const std::bad_alloc&)
    {
        return Error(IDS_INSUFFICIENT_MEMORY);
    }
    catch (...)
    {
        // The bundled 7-Zip code also throws integer errors. No exception
        // is allowed to cross the optional SDK boundary.
        return Error(IDS_ERROR);
    }
}

BOOL C7zClient::ListPanelMembersW(const WCHAR* archivePath,
                                    SalamanderSdk::UnicodeArchivePanelMemberSinkV1 sink,
                                    void* context, UString& password)
{
    SetLastError(ERROR_INVALID_PARAMETER);
    if (!archivePath || !*archivePath || !sink || !WidePanelItems.empty())
        return FALSE;

    try
    {
        CMyComPtr<IInArchive> archive;
        if (!OpenArchiveW(archivePath, &archive, password))
            return FALSE;

        UINT32 count = 0;
        if (archive->GetNumberOfItems(&count) != S_OK)
            return Error(IDS_ERROR);
        const WCHAR* archiveName = wcsrchr(archivePath, L'\\');
        archiveName = archiveName ? archiveName + 1 : archivePath;
        return ListOpenedPanelW(archive, count, archiveName, sink, context);
    }
    catch (const std::bad_alloc&)
    {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return FALSE;
    }
    catch (...)
    {
        SetLastError(ERROR_INVALID_DATA);
        return FALSE;
    }
}

BOOL C7zClient::ListOpenedPanelW(IInArchive* archive, UINT32 count, const WCHAR* archiveName,
                                  SalamanderSdk::UnicodeArchivePanelMemberSinkV1 sink, void* context)
{
    try
    {
        for (UINT32 i = 0; i < count; ++i)
        {
            UString path;
            SalamanderSdk::UnicodeArchiveMemberV1 member{};
            if (!ReadWideArchiveMember(archive, archiveName, i, path, member))
                return Error(IDS_ERROR);

            std::unique_ptr<CItemData> native(new CItemData);
            if (!native || !FillItemData(archive, i, native.get()))
                return Error(IDS_ERROR);
            native->OriginalPath = path;
            // Never authorize legacy extraction/mutation on a row whose
            // presentation name will be supplied by the W host.
            native->LegacyPathExact = FALSE;

            CFileData row{};
            row.Size.SetUI64(member.IsDirectory ? 0 : member.UnpackedSize);
            row.LastWrite = member.LastWrite;
            row.Attr = member.AttributesDefined ? member.Attributes : 0;
            if (row.Attr & FILE_ATTRIBUTE_UNIX_EXTENSION)
            {
                const unsigned short mode = static_cast<unsigned short>(row.Attr >> 16);
                row.IsLink = S_ISLNK(mode) ? 1 : 0;
                row.Attr &= 0xFFFF;
            }
            if (member.IsEncrypted)
                row.Attr |= FILE_ATTRIBUTE_ENCRYPTED;
            if (member.IsDirectory)
            {
                row.Attr |= FILE_ATTRIBUTE_DIRECTORY;
                row.IsLink = 0;
            }
            row.Hidden = (row.Attr & FILE_ATTRIBUTE_HIDDEN) ? 1 : 0;
            row.IconOverlayIndex = ICONOVERLAYINDEX_NOTUSED;
            row.PluginData = reinterpret_cast<DWORD_PTR>(native.get());
            // The interface owns these objects even when the host copies
            // rows or sorts them. No CFileData name allocation or ACP alias.
            WidePanelItems.push_back(std::move(native));
            if (!sink(context, &member, &row))
            {
                SetLastError(ERROR_CANCELLED);
                return FALSE;
            }
        }
        SetLastError(ERROR_SUCCESS);
        return TRUE;
    }
    catch (const std::bad_alloc&)
    {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return FALSE;
    }
    catch (...)
    {
        SetLastError(ERROR_INVALID_DATA);
        return FALSE;
    }
}

BOOL C7zClient::ExtractFilesW(CSalamanderForOperationsAbstract* operations, const WCHAR* archivePath,
                               const SalamanderSdk::UnicodeArchiveMemberV1* expected, DWORD count,
                               const SalamanderSdk::UnicodeArchiveOutputV1* output)
{
    SetLastError(ERROR_INVALID_PARAMETER);
    if (!operations || !operations->ProgressGetHWND() || !archivePath || !*archivePath ||
        !expected || !count || count > INT_MAX || !output || output->Size != sizeof(*output) ||
        !output->WriteMember || !output->CompleteMember)
        return FALSE;

    try
    {
        UString password;
        CMyComPtr<IInArchive> archive;
        if (!OpenArchiveW(archivePath, &archive, password))
            return FALSE;

        UINT32 memberCount = 0;
        if (archive->GetNumberOfItems(&memberCount) != S_OK)
        {
            SetLastError(ERROR_INVALID_DATA);
            return FALSE;
        }
        const WCHAR* archiveName = wcsrchr(archivePath, L'\\');
        archiveName = archiveName ? archiveName + 1 : archivePath;
        std::map<UINT32, UINT64> selection;
        for (DWORD i = 0; i < count; ++i)
        {
            const auto& wanted = expected[i];
            UString path;
            SalamanderSdk::UnicodeArchiveMemberV1 actual{};
            if (wanted.Size != sizeof(wanted) || !wanted.Path || !*wanted.Path ||
                wanted.Index >= memberCount || wanted.IsDirectory || wanted.IsAnti ||
                !ReadWideArchiveMember(archive, archiveName, wanted.Index, path, actual) ||
                !SameWideMember(wanted, actual) ||
                (actual.AttributesDefined &&
                 ((actual.Attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0 ||
                  ((actual.Attributes & FILE_ATTRIBUTE_UNIX_EXTENSION) &&
                   S_ISLNK(actual.Attributes >> 16)))) ||
                !selection.emplace(wanted.Index, wanted.UnpackedSize).second)
            {
                SetLastError(ERROR_INVALID_DATA);
                return FALSE;
            }
        }

        // Sorted indices for the bundled handler, validated on this SAME
        // open archive instance. No output before the full preflight.
        std::vector<UINT32> indices;
        indices.reserve(selection.size());
        for (const auto& member : selection)
            indices.push_back(member.first);

        auto* callbackSpec = new CWideArchiveExtractCallback(
            selection, *output, operations->ProgressGetHWND(), password);
        CMyComPtr<IArchiveExtractCallback> callback(callbackSpec);
        CDecompressParamObject task{};
        task.Archive = archive;
        task.FileIndex = indices.data();
        task.Count = static_cast<int>(indices.size());
        task.Test = false;
        task.Callback = callback;
        const HRESULT result = DoDecompress(operations, &task);
        if (result != S_OK || !callbackSpec->Complete())
        {
            SetLastError(result == E_ABORT ? ERROR_CANCELLED : ERROR_INVALID_DATA);
            return FALSE;
        }
        SetLastError(ERROR_SUCCESS);
        return TRUE;
    }
    catch (const std::bad_alloc&)
    {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return FALSE;
    }
    catch (...)
    {
        SetLastError(ERROR_INVALID_DATA);
        return FALSE;
    }
}

BOOL C7zClient::FillItemData(IInArchive* archive, UINT32 index, C7zClient::CItemData* itemData)
{
    NWindows::NCOM::CPropVariant propVariant;

    // index in the archive
    itemData->Idx = index;

    // whether the file is password protected
    if (archive->GetProperty(index, kpidEncrypted, &propVariant) != S_OK)
        itemData->Encrypted = FALSE;
    else if (propVariant.vt != VT_BOOL)
        itemData->Encrypted = FALSE;
    else
        itemData->Encrypted = VARIANT_BOOLToBool(propVariant.boolVal);

    // size of the compressed file
    if (archive->GetProperty(index, kpidPackSize, &propVariant) != S_OK)
        itemData->PackedSize = 0;
    else if (propVariant.vt == VT_EMPTY)
        itemData->PackedSize = 0;
    else if (!ConvertPropVariantToUInt64(propVariant, itemData->PackedSize))
        itemData->PackedSize = 0;

    // method
    if (archive->GetProperty(index, kpidMethod, &propVariant) != S_OK)
        itemData->SetMethod("Unknown");
    else if (propVariant.vt == VT_EMPTY)
        itemData->SetMethod("None");
    else if (propVariant.vt == VT_BSTR && propVariant.bstrVal != NULL)
        itemData->SetMethod(GetAnsiString(propVariant.bstrVal));
    else
        itemData->SetMethod("Unknown");

    /*  // 06F10701 is the ID for 7zAES, i.e. encryption
//  if (strstr(itemData->Method, "06F10701") != NULL)
  if (strstr(itemData->Method, "7zAES") != NULL)
    itemData->Encrypted = TRUE;
  else
    itemData->Encrypted = FALSE;*/

    return TRUE;
}

BOOL C7zClient::AddFileDir(IInArchive* archive, UINT32 idx,
                           CSalamanderDirectoryAbstract* dir, CPluginDataInterface*& pluginData,
                           BOOL* reportTooLongPathErr, const char* archiveName, BOOL requireComplete,
                           bool& skippedLongPath)
{
    skippedLongPath = false;
    BOOL ret = FALSE;
    LPTSTR p = NULL;
    CFileData fd = {};
    C7zClient::CItemData* itemData = NULL;

    try
    {
        // Validate every structural engine property before allocating or
        // publishing the row. Fresh variants prevent stale union values.
        using Property = Salamander::ArchiveMutationProperty;
        Salamander::ArchiveMutationMetadata metadata;
        if (!Salamander::ReadArchiveListingMetadata<NWindows::NCOM::CPropVariant>(
                [&](Property property, NWindows::NCOM::CPropVariant& value) -> HRESULT
                {
                    switch (property)
                    {
                    case Property::Path: return archive->GetProperty(idx, kpidPath, &value);
                    case Property::ModificationTime: return archive->GetProperty(idx, kpidMTime, &value);
                    case Property::Attributes: return archive->GetProperty(idx, kpidAttrib, &value);
                    case Property::Directory: return archive->GetProperty(idx, kpidIsDir, &value);
                    case Property::Size: return archive->GetProperty(idx, kpidSize, &value);
                    }
                    return E_INVALIDARG;
                }, requireComplete != FALSE, metadata))
            return SysError(IDS_ERROR, ERROR_INVALID_DATA);

        UString originalPath(metadata.Path.c_str());
        CSysString path = GetAnsiString(originalPath);
        if (originalPath.IsEmpty())
        {
            // Preserve the first unnamed-stream fallback but never map
            // multiple unnamed records to one legacy panel identity.
            if (idx != 0)
                return SysError(IDS_ERROR, ERROR_INVALID_DATA);
            path = archiveName;
            int dot = path.ReverseFind('.');
            if (dot >= 0)
                path.Delete(dot, path.Len() - dot);
            if (path.IsEmpty())
                return SysError(IDS_ERROR, ERROR_INVALID_DATA);
            originalPath = GetUnicodeString(path);
        }
        const UString roundTrip = GetUnicodeString(path);
        const BOOL legacyPathExact = wcscmp(originalPath.Ptr(), roundTrip.Ptr()) == 0;
        // The current SDK and extraction callbacks are still ANSI. A lossy
        // conversion is not a complete listing for delete-after-unpack.
        if (requireComplete && !legacyPathExact)
            return SysError(IDS_ERROR, ERROR_NO_UNICODE_TRANSLATION);

        p = new TCHAR[path.Len() + 2]; // lengthof('\\' + '\0') == 2
        // The typecast to LPCTSTR tells the compiler to call operator const T*() on the returned AString object
        _stprintf(p, "\\%s", (LPCTSTR)path);

        // name
        LPTSTR fileName = _tcsrchr(p, '\\');
        if (fileName != NULL)
        {
            *fileName = '\0';
            fileName++;
        }
        LPTSTR filePath = p;

        fd.Name = SalamanderGeneral->DupStr(fileName);
        if (fd.Name == NULL)
        {
            Error(IDS_INSUFFICIENT_MEMORY);
            throw FALSE;
        } // if

        fd.NameLen = _tcslen(fd.Name);
        LPTSTR s = _tcsrchr(fd.Name, '.');
        if (s != NULL)
            fd.Ext = s + 1; // ".cvspass" is treated as an extension on Windows ...
        else
            fd.Ext = fd.Name + fd.NameLen;

        itemData = new C7zClient::CItemData;
        if (!itemData)
        {
            Error(IDS_INSUFFICIENT_MEMORY);
            throw FALSE;
        }

        if (!FillItemData(archive, idx, itemData))
        {
            throw FALSE;
        }
        itemData->OriginalPath = originalPath;
        itemData->LegacyPathExact = legacyPathExact;
        fd.PluginData = (DWORD_PTR)itemData;

        // Structural metadata has already been checked and copied.
        fd.LastWrite = metadata.LastWrite;
        fd.DosName = NULL;
        fd.IsLink = 0;
        fd.Attr = metadata.Attributes;

        if (fd.Attr & FILE_ATTRIBUTE_UNIX_EXTENSION)
        {
            unsigned short mode = fd.Attr >> 16; // stat.st_mode

            if (S_ISLNK(mode))
            {
                fd.IsLink = TRUE;
            }
            fd.Attr &= 0xFFFF; // Get rid of st_mode
        }

        if (itemData->Encrypted)
            fd.Attr |= FILE_ATTRIBUTE_ENCRYPTED;

        fd.Hidden = (fd.Attr & FILE_ATTRIBUTE_HIDDEN) ? 1 : 0;
        fd.IsOffline = 0;

        if (metadata.IsDirectory)
        {
            fd.Size = CQuadWord(0, 0);
            fd.Attr |= FILE_ATTRIBUTE_DIRECTORY;
            fd.IsLink = 0;

            if (!SortByExtDirsAsFiles)
                fd.Ext = fd.Name + fd.NameLen; // directories have no extension

            if (dir && !dir->AddDir(filePath, fd, pluginData))
            {
                // dir->Clear(pluginData);  // Petr: no reason to throw the rest away
                if (_tcslen(filePath) > MAX_PATH - 5) // historical legacy path-limit heuristic
                {
                    skippedLongPath = !requireComplete;
                    if (*reportTooLongPathErr)
                    {
                        Error(IDS_ERRADDDIR_TOOLONG);
                        *reportTooLongPathErr = FALSE; // Petr: prevent repeated too-long-path reports, there can be many
                    }
                }
                else
                    Error(IDS_ERROR);
                throw FALSE;
            }
        }
        else
        {
            fd.Size.Value = metadata.Size;
            // Which is better? Checking *.lnk/pif/url extensions, Unix flags, or both? We do both.
            fd.IsLink |= SalamanderGeneral->IsFileLink(fd.Ext);

            // file
            if (dir && !dir->AddFile(filePath, fd, pluginData))
            {
                // dir->Clear(pluginData);  // Petr: no reason to throw the rest away
                if (_tcslen(filePath) > MAX_PATH - 5) // historical legacy path-limit heuristic
                {
                    skippedLongPath = !requireComplete;
                    if (*reportTooLongPathErr)
                    {
                        Error(IDS_ERRADDFILE_TOOLONG);
                        *reportTooLongPathErr = FALSE; // Petr: prevent repeated too-long-path reports, there can be many
                    }
                }
                else
                    Error(IDS_ERROR);
                throw FALSE;
            }
        }
        ret = TRUE;
    }
    catch (const std::bad_alloc&)
    {
        skippedLongPath = false;
        ret = Error(IDS_INSUFFICIENT_MEMORY);
    }
    catch (int e)
    {
        // Win32 BOOL is int: both our FALSE sentinel and the bundled
        // string-library integer errors arrive here. Never treat a nonzero
        // exception code as success or transfer ownership on that path.
        ret = FALSE;
        if (e != FALSE)
        {
            skippedLongPath = false;
            SysError(IDS_ERROR, ERROR_NO_UNICODE_TRANSLATION);
        }
    }
    catch (...)
    {
        ret = FALSE;
        skippedLongPath = false;
        SysError(IDS_ERROR, ERROR_INVALID_DATA);
    }

    // Ownership transfers only on a successful AddFile/AddDir. The same
    // cleanup covers metadata/string allocation failures and rejected rows.
    if (!ret || dir == NULL)
    {
        if (fd.Name != NULL)
            SalamanderGeneral->Free(fd.Name);
        delete itemData;
    }
    delete[] p;

    return ret;
}

// Validate every selected record against the reopened archive before the
// legacy worker is allowed to create output files or rewrite the archive.
// This detects shifted/reused indices and lossy legacy names; it is not a
// cryptographic proof that a same-name, same-size member has not changed.
BOOL C7zClient::ValidateLegacySelection(IInArchive* archive, const char* archiveName,
                                        TIndirectArray<CArchiveItemInfo>* items)
{
    try
    {
        UINT32 count = 0;
        if (!archive || !archiveName || !items || archive->GetNumberOfItems(&count) != S_OK)
            return Error(IDS_ERROR);

        const char* basename = strrchr(archiveName, '\\');
        basename = basename ? basename + 1 : archiveName;
        std::map<UINT32, bool> seen;
        for (int i = 0; i < items->Count; ++i)
        {
            const CArchiveItemInfo* selected = (*items)[i];
            if (!selected || !selected->FileData || !selected->FileData->PluginData)
                return SysError(IDS_ERROR, ERROR_INVALID_DATA);
            const CFileData* fd = selected->FileData;
            const auto* id = reinterpret_cast<const CItemData*>(fd->PluginData);
            if (!id->LegacyPathExact)
                return SysError(IDS_ERROR, ERROR_NO_UNICODE_TRANSLATION);
            if (id->Idx >= count || !seen.emplace(id->Idx, true).second)
                return SysError(IDS_ERROR, ERROR_INVALID_DATA);

            NWindows::NCOM::CPropVariant prop;
            UString path;
            if (archive->GetProperty(id->Idx, kpidPath, &prop) != S_OK ||
                (prop.vt != VT_BSTR && prop.vt != VT_EMPTY))
                return SysError(IDS_ERROR, ERROR_INVALID_DATA);
            if (prop.vt == VT_BSTR && prop.bstrVal != NULL)
            {
                if (wcslen(prop.bstrVal) != SysStringLen(prop.bstrVal))
                    return SysError(IDS_ERROR, ERROR_INVALID_DATA);
                path.SetFromBstr(prop.bstrVal);
            }
            if (path.IsEmpty())
            {
                if (id->Idx != 0)
                    return SysError(IDS_ERROR, ERROR_INVALID_DATA);
                CSysString name = basename;
                const int dot = name.ReverseFind('.');
                if (dot >= 0)
                    name.Delete(dot, name.Len() - dot);
                path = GetUnicodeString(name);
            }
            if (wcscmp(path.Ptr(), id->OriginalPath.Ptr()) != 0)
                return SysError(IDS_ERROR, ERROR_INVALID_DATA);

            if (archive->GetProperty(id->Idx, kpidIsDir, &prop) != S_OK ||
                prop.vt != VT_BOOL || VARIANT_BOOLToBool(prop.boolVal) != selected->IsDir)
                return SysError(IDS_ERROR, ERROR_INVALID_DATA);
            if (!selected->IsDir)
            {
                UINT64 size = 0;
                if (archive->GetProperty(id->Idx, kpidSize, &prop) != S_OK ||
                    !::ConvertPropVariantToUInt64(prop, size) || size != fd->Size.Value)
                    return SysError(IDS_ERROR, ERROR_INVALID_DATA);
            }
        }
        return TRUE;
    }
    catch (const std::bad_alloc&)
    {
        return Error(IDS_INSUFFICIENT_MEMORY);
    }
    catch (...)
    {
        return SysError(IDS_ERROR, ERROR_INVALID_DATA);
    }
}

static int
compare(const void* arg1, const void* arg2)
{
    const UINT32 a = *static_cast<const UINT32*>(arg1);
    const UINT32 b = *static_cast<const UINT32*>(arg2);
    return a < b ? -1 : (a > b ? 1 : 0);
}

int C7zClient::Decompress(CSalamanderForOperationsAbstract* salamander, const char* archiveName, const char* outDir,
                          TIndirectArray<CArchiveItemInfo>* itemList, UString& password, BOOL silentDelete /* = FALSE*/)
{
    CMyComPtr<IInArchive> inArchive;

    if (!OpenArchive(archiveName, &inArchive, password) ||
        !ValidateLegacySelection(inArchive, archiveName, itemList))
        return OPER_CANCEL;

    UINT32* fileIndex = NULL;
    int ret = OPER_OK;

    try
    {
        if (inArchive == NULL)
        { // Is this test really needed?
            Error(IDS_ERROR);
            throw OPER_CANCEL;
        }

        fileIndex = new UINT32[itemList->Count];
        if (fileIndex == NULL)
        {
            Error(IDS_INSUFFICIENT_MEMORY);
            throw OPER_CANCEL;
        }

        // create an array of indices for extraction
        int count = 0;
        ItemsToExtractMap itemsToExtract;
        int i;
        for (i = 0; i < itemList->Count; i++)
        {
            CArchiveItemInfo* aii = (*itemList)[i];
            if (aii == NULL)
                continue;
            const CFileData* fd = aii->FileData;
            if (fd == NULL)
                continue;
            CItemData* id = (CItemData*)fd->PluginData;
            if (id != NULL)
            {
                try
                {
                    itemsToExtract[id->Idx] = aii;
                    fileIndex[count++] = id->Idx;
                }
                catch (const std::bad_alloc&)
                {
                    Error(IDS_INSUFFICIENT_MEMORY);
                    throw OPER_CANCEL;
                }
            }
            else
                TRACE_I("C7zClient::Decompress(): PluginData == NULL (this should not happen!)");
        }

        // setup callback
        CExtractCallbackImp* extractCallbackSpec = new CExtractCallbackImp(salamander->ProgressGetHWND(), password, itemsToExtract /*, fileIndex, count*/);
        if (extractCallbackSpec == NULL)
        {
            Error(IDS_INSUFFICIENT_MEMORY);
            return OPER_CANCEL;
        }
        CMyComPtr<IArchiveExtractCallback> extractCallback(extractCallbackSpec);

        FILETIME ft;
        extractCallbackSpec->Init(inArchive, outDir /*,&archiveItems*/, ft, 0, silentDelete);
        qsort(fileIndex, count, sizeof(fileIndex[0]), compare);

        // start extraction in a thread
        // this craziness is here because 7za.dll is multi-threaded and could not display our message boxes
        CDecompressParamObject dpo;
        dpo.Archive = inArchive;
        dpo.FileIndex = fileIndex;
        dpo.Count = count;
        dpo.Test = FALSE;
        dpo.Callback = extractCallback;

        HRESULT result = DoDecompress(salamander, &dpo);

        ret = (result == E_ABORT) ? OPER_CANCEL : ((result == S_OK) ? OPER_OK : OPER_CONTINUE);

        // check the thread's return code
        if (ret == OPER_CANCEL)
            extractCallbackSpec->Cleanup();
    }
    catch (int e)
    {
        ret = e;
    }

    delete[] fileIndex;

    return ret;
} /* C7zClient::Decompress */

int C7zClient::TestArchive(CSalamanderForOperationsAbstract* salamander, const char* fileName)
{
    CMyComPtr<IInArchive> inArchive;
    UString Password;

    if (!OpenArchive(fileName, &inArchive, Password, FALSE))
        return OPER_CANCEL;

    int ret = OPER_CONTINUE;

    try
    {

        // setup callback
        ItemsToExtractMap itemsToExtract; // Can stay empty because testing decompresses everything
        CExtractCallbackImp* extractCallbackSpec = new CExtractCallbackImp(salamander->ProgressGetHWND(), Password, itemsToExtract);
        if (extractCallbackSpec == NULL)
        {
            Error(IDS_INSUFFICIENT_MEMORY);
            throw OPER_CANCEL;
        }
        CMyComPtr<IArchiveExtractCallback> extractCallback(extractCallbackSpec);

        extractCallbackSpec->InitTest();

        // start extraction in a thread
        // this craziness is here because 7za.dll is multi-threaded and could not display our message boxes
        CDecompressParamObject dpo;
        dpo.Archive = inArchive;
        dpo.FileIndex = NULL;
        dpo.Count = 0xFFFFFFFF /*this will extract entire archive*/;
        dpo.Test = TRUE;
        dpo.Callback = extractCallback;

        HRESULT result = DoDecompress(salamander, &dpo);

        ret = (extractCallbackSpec->NumErrors > 0) ? OPER_CONTINUE : ((result == E_ABORT) ? OPER_CANCEL : ((result == S_OK) ? OPER_OK : OPER_CONTINUE));
    }
    catch (BOOL e)
    {
        ret = e;
    }

    return ret;
} /* C7zClient::TestArchive */

int C7zClient::GetArchiveItemList(IInArchive* archive, TIndirectArray<CArchiveItem>** archiveItems, UINT32* numItems)
{
    *archiveItems = NULL;
    *numItems = 0;
    UINT32 itemCount = 0;
    if (!archive || archive->GetNumberOfItems(&itemCount) != S_OK || itemCount > INT_MAX ||
        static_cast<UINT64>(itemCount) * sizeof(CArchiveItem*) > SIZE_MAX)
    {
        Error(IDS_ERROR);
        return OPER_CANCEL;
    }

    try
    {
        // A zero-entry archive is valid. The legacy array requires a positive
        // initial capacity, and it can report allocation errors without throwing.
        std::unique_ptr<TIndirectArray<CArchiveItem>> items(
            new TIndirectArray<CArchiveItem>(itemCount ? static_cast<int>(itemCount) : 1, 20, dtDelete));
        if (!items || !items->IsGood())
        {
            Error(IDS_INSUFFICIENT_MEMORY);
            return OPER_CANCEL;
        }

        for (UINT32 i = 0; i < itemCount; ++i)
        {
            using Property = Salamander::ArchiveMutationProperty;
            Salamander::ArchiveMutationMetadata metadata;
            const bool valid = Salamander::ReadArchiveMutationMetadata<NWindows::NCOM::CPropVariant>(
                [&](Property property, NWindows::NCOM::CPropVariant& value) -> HRESULT
                {
                    switch (property)
                    {
                    case Property::Path: return archive->GetProperty(i, kpidPath, &value);
                    case Property::ModificationTime: return archive->GetProperty(i, kpidMTime, &value);
                    case Property::Attributes: return archive->GetProperty(i, kpidAttrib, &value);
                    case Property::Directory: return archive->GetProperty(i, kpidIsDir, &value);
                    case Property::Size: return archive->GetProperty(i, kpidSize, &value);
                    }
                    return E_INVALIDARG;
                }, metadata);
            if (!valid)
            {
                SysError(IDS_ERROR, ERROR_INVALID_DATA);
                return OPER_CANCEL;
            }

            std::unique_ptr<CArchiveItem> item(new CArchiveItem(i, UString(metadata.Path.c_str()),
                metadata.Size, metadata.Attributes, metadata.LastWrite, metadata.IsDirectory));
            if (!item || items->Add(item.get()) != static_cast<int>(i))
            {
                Error(IDS_INSUFFICIENT_MEMORY);
                return OPER_CANCEL;
            }
            item.release();
        }

        *numItems = itemCount;
        *archiveItems = items.release();
        return OPER_OK;
    }
    catch (const std::bad_alloc&)
    {
        Error(IDS_INSUFFICIENT_MEMORY);
        return OPER_CANCEL;
    }
    catch (...)
    {
        SysError(IDS_ERROR, ERROR_INVALID_DATA);
        return OPER_CANCEL;
    }
} /* C7zClient::GetArchiveItemList */

//
// archiveItems - items in the archive
// deleteItems - items that will be removed from the archive
// updateList - the resulting list of items that will remain in the archive
//
int C7zClient::DeleteMakeUpdateList(TIndirectArray<CArchiveItem>* archiveItems, TIndirectArray<CArchiveItemInfo>* deleteList,
                                    TIndirectArray<CUpdateInfo>* updateList)
{
    // produce updateList from archiveItems and deleteList, which is the list of items that will remain in the archive
    int archIdx;
    for (archIdx = 0; archIdx < archiveItems->Count; archIdx++)
    {
        // obtain the index of an item in the archive
        int archItemIdx = (*archiveItems)[archIdx]->Idx;
        bool bToBeDeleted = false;

        int delIdx;
        for (delIdx = 0; delIdx < deleteList->Count; delIdx++)
        {
            CArchiveItemInfo* aii = (*deleteList)[delIdx];
            if (aii != NULL)
            {
                const CFileData* fd = aii->FileData;
                if (fd != NULL)
                {
                    CItemData* id = (CItemData*)fd->PluginData;
                    if (id != NULL)
                    {
                        if ((UINT32)archItemIdx == id->Idx)
                        {
                            bToBeDeleted = true;
                            deleteList->Delete(delIdx);
                            break;
                        }
                    }
                }
            }
        }
        if (!bToBeDeleted)
        {
            CUpdateInfo* ui = new CUpdateInfo;
            if (ui == NULL)
            {
                Error(IDS_INSUFFICIENT_MEMORY);
                return OPER_CANCEL;
            }
            ui->ExistsInArchive = 1;
            ui->ArchiveItemIndex = archItemIdx;
            ui->ExistsOnDisk = 1;
            ui->FileItemIndex = -1;
            ui->IsAnti = false;
            ui->NewData = ui->NewProperties = false;
            updateList->Add(ui);
        }
    }

    if (deleteList->Count != 0)
    {
        SysError(IDS_ERROR, ERROR_INVALID_DATA);
        return OPER_CANCEL;
    }
    return OPER_OK;
} /* C7zClient::DeleteMakeUpdateList */

// Preserve the existing retryable 7-Zip stream implementation while
// transferring a duplicate of the exclusive staging handle to it.
static DWORD AttachMutationStage(Salamander::ArchiveMutationStage& stage, CRetryableOutFileStream& stream)
{
    HANDLE writer = INVALID_HANDLE_VALUE;
    const DWORD error = stage.DuplicateForWriter(writer);
    if (error != ERROR_SUCCESS)
        return error;
    if (!stream.File.AttachOwnedHandle(writer))
    {
        CloseHandle(writer);
        return ERROR_INVALID_HANDLE;
    }
    stream.ProcessedSize = 0;
    return ERROR_SUCCESS;
}

static void ReportMutationReplacementError(const char* archiveName, const char* stageName,
                                           const Salamander::ArchiveMutationOriginal& original, DWORD error)
{
    if (!original.NeedsRecovery())
    {
        SysError(IDS_CANT_MOVE_TMPARCHIVE, error, FALSE, stageName);
        return;
    }
    // Preserve the established error caption. The extra paths are necessary
    // when the original may be at its recovery name rather than the target.
    const UString title = GetUnicodeString(LoadStr(IDS_PLUGINNAME));
    std::wstring message = L"Archive publication or recovery failed.\n\nArchive: ";
    message += GetUnicodeString(archiveName).Ptr();
    message += L"\nStaging name (may have been published): ";
    message += GetUnicodeString(stageName).Ptr();
    message += L"\nOriginal recovery name: ";
    message += original.RecoveryPath();
    message += L"\nRecovery record: ";
    message += original.RecordPath();
    message += L"\n\nDo not overwrite or delete these files by name alone.\n\n";
    message += GetUnicodeString(SalamanderGeneral->GetErrorText(error)).Ptr();
    MessageBoxW(SalamanderGeneral->GetMsgBoxParent(), message.c_str(), title.Ptr(),
        MB_OK | MB_ICONEXCLAMATION);
}

int C7zClient::Delete(CSalamanderForOperationsAbstract* salamander, const char* archiveName,
                      TIndirectArray<CArchiveItemInfo>* deleteList, bool passwordIsDefined, UString& password)
{
    const UString target = GetUnicodeString(archiveName);
    Salamander::ArchiveMutationOriginal original;
    const DWORD openError = original.Open(target.Ptr());
    if (openError != ERROR_SUCCESS)
    {
        SysError(IDS_CANT_UPDATE_ARCHIVE, openError, FALSE, archiveName);
        return OPER_CANCEL;
    }
    CMyComPtr<IInArchive> inArchive;
    if (!OpenArchive(archiveName, &inArchive, password, FALSE, &original) ||
        !ValidateLegacySelection(inArchive, archiveName, deleteList))
        return OPER_CANCEL;

    Salamander::ArchiveMutationStage stage;
    const DWORD stageError = stage.CreateForTarget(target.Ptr(), true);
    if (stageError != ERROR_SUCCESS)
    {
        SysError(IDS_CANT_CREATE_TMPFILE, stageError, FALSE);
        return OPER_CANCEL;
    }
    const AString tmpName = GetAnsiString(UString(stage.Path().c_str()));

    int ret = OPER_CANCEL;
    TIndirectArray<CArchiveItem>* archiveItems = NULL;

    try
    {
        //    HRESULT result;
        CMyComPtr<IOutArchive> outArchive;

        CMyComPtr<IInArchive> archive2 = inArchive;
        if (archive2.QueryInterface(IID_IOutArchive, &outArchive) != S_OK)
        {
            Error(IDS_UPDATE_NOT_SUPPORTED);
            throw OPER_CANCEL;
        }

        //
        CRetryableOutFileStream* outStreamSpec = new CRetryableOutFileStream(salamander->ProgressGetHWND());
        if (outStreamSpec == NULL)
        {
            Error(IDS_INSUFFICIENT_MEMORY);
            throw OPER_CANCEL;
        }
        CMyComPtr<IOutStream> outStream(outStreamSpec);

        const DWORD streamError = AttachMutationStage(stage, *outStreamSpec);
        if (streamError != ERROR_SUCCESS)
        {
            SysError(IDS_CANT_CREATE_TMPFILE, streamError, FALSE);
            throw OPER_CANCEL;
        }

        // list the archive contents
        UINT32 numItems = 0;
        if (GetArchiveItemList(inArchive, &archiveItems, &numItems) == OPER_CANCEL)
            throw OPER_CANCEL;

        TIndirectArray<CUpdateInfo> updateList(numItems, 20, dtDelete);
        if (DeleteMakeUpdateList(archiveItems, deleteList, &updateList) == OPER_CANCEL)
            throw OPER_CANCEL;

        CArchiveUpdateCallback* updateCallbackSpec = new CArchiveUpdateCallback(salamander->ProgressGetHWND());
        if (updateCallbackSpec == NULL)
        {
            Error(IDS_INSUFFICIENT_MEMORY);
            throw OPER_CANCEL;
        }
        CMyComPtr<IArchiveUpdateCallback> updateCallback(updateCallbackSpec);

        //    updateCallbackSpec->Init(NULL, archiveItems, &updateList, passwordIsDefined, password);
        updateCallbackSpec->FileItems = NULL;
        updateCallbackSpec->ArchiveItems = archiveItems;
        updateCallbackSpec->UpdateList = &updateList;

        updateCallbackSpec->PasswordIsDefined = passwordIsDefined;
        updateCallbackSpec->Password = password;
        updateCallbackSpec->AskPassword = passwordIsDefined;

        // TODO: what about delete? Can the compression parameters be loaded, and do they need to be set at all?
        //    SetCompressionParams(outArchive, compr);

        // start update in a thread
        // this craziness is here because 7za.dll is multi-threaded and could not display our message boxes
        CUpdateParamObject upo;
        upo.Archive = outArchive;
        upo.Stream = outStream;
        upo.Count = updateList.Count;
        upo.Callback = updateCallback;

        HRESULT result = DoUpdate(salamander, &upo);

        ret = (result == E_ABORT) ? OPER_CANCEL : ((result == S_OK) ? OPER_OK : OPER_CONTINUE);

        outArchive.Release();
        outStream.Release();

        //    if (result == E_ABORT) throw OPER_CANCEL;
        if (ret == OPER_OK)
        {
            // The decoder succeeded. From here on, never delete the
            // completed staging name, even on a publication failure.
            const DWORD flushError = stage.Complete();
            if (flushError != ERROR_SUCCESS)
            {
                SysError(IDS_CANT_MOVE_TMPARCHIVE, flushError, FALSE, tmpName.Ptr());
                throw OPER_CANCEL;
            }
            if (inArchive->Close() != S_OK)
            {
                SysError(IDS_CANT_MOVE_TMPARCHIVE, ERROR_INVALID_DATA, FALSE, tmpName.Ptr());
                throw OPER_CANCEL;
            }
            const DWORD publicationError = original.Replace(stage);
            if (publicationError != ERROR_SUCCESS)
            {
                ReportMutationReplacementError(archiveName, tmpName.Ptr(), original, publicationError);
                throw OPER_CANCEL;
            }
        }
        else
        {
            if (ret == OPER_CANCEL)
                throw OPER_CANCEL;

            NWindows::NCOM::CPropVariant propVariant;
            inArchive->GetArchiveProperty(kpidSolid, &propVariant);
            // report the error and make it clear it is not our fault
            Error(VARIANT_BOOLToBool(propVariant.boolVal) ? IDS_7Z_SOLID_DELETE_UNSUP : IDS_7Z_UPDATE_ERROR);
    
        }

        //    ret = (result == S_OK) ? OPER_OK : OPER_CONTINUE;
    }
    catch (int e)
    {
        ret = e;
    }
    catch (const std::bad_alloc&)
    {
        Error(IDS_INSUFFICIENT_MEMORY);
        ret = OPER_CANCEL;
    }
    catch (...)
    {
        SysError(IDS_ERROR, ERROR_INVALID_DATA);
        ret = OPER_CANCEL;
    }

    delete archiveItems;
    const DWORD cleanupError = stage.Close();
    if (cleanupError != ERROR_SUCCESS)
    {
        SysError(IDS_CANT_MOVE_TMPARCHIVE, cleanupError, FALSE, tmpName.Ptr());
        ret = OPER_CANCEL;
    }

    return ret;
} /* C7zClient::Delete */

struct CSortItem
{
    const UString* String;
    int Index;
};

static int __cdecl CompareStrings(const void* a1, const void* a2)
{
    const UString& s1 = *((CSortItem*)a1)->String;
    const UString& s2 = *((CSortItem*)a2)->String;
    return MyStringCompareNoCase(s1, s2);
}

static void
IndirectSort(UStringVector& strings, CIntVector& indexes)
{
    indexes.Clear();
    if (strings.IsEmpty())
        return;
    int numItems = strings.Size();
    //CPointerVector pointers;
    //pointers.Reserve(numItems);
    indexes.Reserve(numItems);
    TDirectArray<CSortItem> pointers(numItems, 1);
    int i;
    for (i = 0; i < numItems; i++)
    {
        CSortItem si;
        si.String = &strings[i];
        si.Index = i;
        pointers.Add(si);
    }
    qsort(&pointers[0], numItems, sizeof(CSortItem), CompareStrings);
    for (i = 0; i < numItems; i++)
    {
        indexes.Add(pointers[i].Index);
    }
}

static int
AddFileUpdateInfo(TIndirectArray<CUpdateInfo>* updateList, int fileIdx)
{
    CUpdateInfo* ui = new CUpdateInfo;
    if (ui == NULL)
    {
        Error(IDS_INSUFFICIENT_MEMORY);
        return OPER_CANCEL;
    }

    ui->NewData = true;
    ui->NewProperties = true;
    ui->ExistsInArchive = false;
    ui->FileItemIndex = fileIdx;
    ui->ExistsOnDisk = true;
    ui->IsAnti = false;
    ui->ExistsInArchive = false;
    updateList->Add(ui);

    return OPER_OK;
}

static int
AddArchiveUpdateInfo(TIndirectArray<CUpdateInfo>* updateList, int archiveIdx)
{
    CUpdateInfo* ui = new CUpdateInfo;
    if (ui == NULL)
    {
        Error(IDS_INSUFFICIENT_MEMORY);
        return OPER_CANCEL;
    }
    ui->ExistsInArchive = true;
    ui->ArchiveItemIndex = archiveIdx;
    ui->ExistsOnDisk = true;
    ui->FileItemIndex = -1;
    ui->IsAnti = false;
    ui->NewData = ui->NewProperties = false;
    updateList->Add(ui);

    return OPER_OK;
}

int C7zClient::UpdateMakeUpdateList(TIndirectArray<CFileItem>* fileList, TIndirectArray<CArchiveItem>* archiveItems,
                                    TIndirectArray<CUpdateInfo>* updateList)
{
    int i;

    // variables for the overwrite dialog
    BOOL overwriteSilent = FALSE;
    enum EOperationMode
    {
        Ask,
        Overwrite,
        Skip
    } overwriteMode = Ask;

    // logically sort fileList
    CIntVector fileIndexes;
    UStringVector fileNames;
    int fileItemCount = fileList->Count;
    for (i = 0; i < fileItemCount; i++)
        fileNames.Add((*fileList)[i]->Name);
    IndirectSort(fileNames, fileIndexes);

    // logically sort archiveList
    CIntVector archiveIndexes;
    UStringVector archiveNames;
    int archiveItemCount = archiveItems->Count;
    for (i = 0; i < archiveItemCount; i++)
        archiveNames.Add((*archiveItems)[i]->Name);
    IndirectSort(archiveNames, archiveIndexes);

    int fileIterIndex = 0;
    int archiveIterIndex = 0;
    while (fileIterIndex < fileItemCount && archiveIterIndex < archiveItemCount)
    {
        int fileIdx = fileIndexes[fileIterIndex];
        int archiveIdx = archiveIndexes[archiveIterIndex];

        CFileItem* fi = (*fileList)[fileIdx];
        const CArchiveItem* ai = (*archiveItems)[archiveIdx];
        int cmpRes = MyStringCompareNoCase(fi->Name, ai->Name);

        if (cmpRes < 0)
        {
            if (AddFileUpdateInfo(updateList, fileIdx) == OPER_CANCEL)
                return OPER_CANCEL;
            fileIterIndex++;
        }
        else if (cmpRes > 0)
        {
            if (AddArchiveUpdateInfo(updateList, archiveIdx) == OPER_CANCEL)
                return OPER_CANCEL;
            archiveIterIndex++;
        }
        else // cmpRes == 0
        {
            if (!ai->IsDir)
            {
                // overwriting only matters for files
                EOperationMode mode = overwriteMode;

                if (mode == Ask)
                {
                    char fifd[1024], aifd[1024];
                    GetInfo(fifd, &fi->LastWriteTime, fi->Size);
                    GetInfo(aifd, &ai->LastWrite, ai->Size);

                    int userAct = SalamanderGeneral->DialogOverwrite(SalamanderGeneral->GetMsgBoxParent(), BUTTONS_YESALLSKIPCANCEL,
                                                                     GetAnsiString(ai->Name), aifd, GetAnsiString(fi->FullPath), fifd);

                    switch (userAct)
                    {
                    case DIALOG_YES:
                        mode = Overwrite;
                        break;
                    case DIALOG_ALL:
                        mode = Overwrite;
                        overwriteSilent = TRUE;
                        break;
                    case DIALOG_SKIP:
                        mode = Skip;
                        break;
                    case DIALOG_SKIPALL:
                        mode = Skip;
                        overwriteSilent = TRUE;
                        break;
                    case DIALOG_CANCEL:
                        return OPER_CANCEL;
                    }

                    if (overwriteSilent)
                        overwriteMode = mode;
                }

                switch (mode)
                {
                case Overwrite:
                    if (AddFileUpdateInfo(updateList, fileIdx) == OPER_CANCEL)
                        return OPER_CANCEL;
                    fi->CanDelete = TRUE;
                    break;

                case Skip:
                    if (AddArchiveUpdateInfo(updateList, archiveIdx) == OPER_CANCEL)
                        return OPER_CANCEL;
                    fi->CanDelete = FALSE;
                    break;
                } // switch
            }

            fileIterIndex++;
            archiveIterIndex++;
        }
    }
    // finish building the list
    for (; fileIterIndex < fileItemCount; fileIterIndex++)
    {
        if (AddFileUpdateInfo(updateList, fileIndexes[fileIterIndex]) == OPER_CANCEL)
            return OPER_CANCEL;
    }

    for (; archiveIterIndex < archiveItemCount; archiveIterIndex++)
    {
        if (AddArchiveUpdateInfo(updateList, archiveIndexes[archiveIterIndex]) == OPER_CANCEL)
            return OPER_CANCEL;
    }

    return OPER_OK;
} /* C7zClient::UpdateMakeUpdateList */

// set compression parameters according to the plugin configuration
HRESULT
C7zClient::SetCompressionParams(IOutArchive* outArchive, CCompressParams* compressParams)
{
    CMyComPtr<ISetProperties> setProperties;
    if (outArchive->QueryInterface(IID_ISetProperties, (void**)&setProperties) == S_OK)
    {
        std::vector<NWindows::NCOM::CPropVariant> values;
        CRecordVector<const wchar_t*> names;

        // compression level
        names.Add(L"x");
        values.push_back(NWindows::NCOM::CPropVariant((UINT32)compressParams->CompressLevel));

        // solid archive
        names.Add(L"s");
        values.push_back(NWindows::NCOM::CPropVariant(compressParams->SolidArchive ? L"2g" : L"off"));

        // TODO: multi volume options

        // set compression parameters only if we are really compressing
        // set them as the last step
        if (compressParams->CompressLevel != COMPRESS_LEVEL_STORE)
        {
            char dictSizeStr[32];
            NWindows::NCOM::CPropVariant prop;
            switch (compressParams->Method)
            {
            case CCompressParams::LZMA:
                // set method
                names.Add(L"0");
                values.push_back(NWindows::NCOM::CPropVariant(L"LZMA"));

                // set dictionary size
                names.Add(L"0d");
                sprintf(dictSizeStr, "%dB", compressParams->DictSize * 1024); // DictSize is in KB
                values.push_back(NWindows::NCOM::CPropVariant(GetUnicodeString(dictSizeStr)));

                // set word size
                names.Add(L"0fb");
                prop = compressParams->WordSize;
                values.push_back(prop);
                break;

            case CCompressParams::LZMA2:
                // set method
                names.Add(L"0");
                values.push_back(NWindows::NCOM::CPropVariant(L"LZMA2"));

                // set dictionary size
                names.Add(L"0d");
                sprintf(dictSizeStr, "%dB", compressParams->DictSize * 1024); // DictSize is provided in KB
                values.push_back(NWindows::NCOM::CPropVariant(GetUnicodeString(dictSizeStr)));

                // set word size
                names.Add(L"0fb");
                prop = compressParams->WordSize;
                values.push_back(prop);
                break;

            case CCompressParams::PPMd:
                // set method
                names.Add(L"0");
                values.push_back(NWindows::NCOM::CPropVariant(L"PPMd"));

                // set dictionary size
                names.Add(L"0mem");
                sprintf(dictSizeStr, "%dB", compressParams->DictSize * 1024); // DictSize is provided in KB
                values.push_back(NWindows::NCOM::CPropVariant(GetUnicodeString(dictSizeStr)));

                // set word size
                names.Add(L"0o");
                prop = compressParams->WordSize;
                values.push_back(prop);
                break;
            } // switch
        }

        RINOK(setProperties->SetProperties(&names.Front(), &values.front(), names.Size()));
    }

    return S_OK;
}

int C7zClient::Update(CSalamanderForOperationsAbstract* salamander, const char* archiveName,
                      const char* srcPath, BOOL isNewArchive, TIndirectArray<CFileItem>* fileList,
                      CCompressParams* compressParams, bool passwordIsDefined, UString password)
{
    const UString target = GetUnicodeString(archiveName);
    Salamander::ArchiveMutationOriginal original;
    if (!isNewArchive)
    {
        const DWORD openError = original.Open(target.Ptr());
        if (openError != ERROR_SUCCESS)
        {
            SysError(IDS_CANT_UPDATE_ARCHIVE, openError, FALSE, archiveName);
            return OPER_CANCEL;
        }
    }
    Salamander::ArchiveMutationStage stage;
    const DWORD stageError = stage.CreateForTarget(target.Ptr(), !isNewArchive);
    if (stageError != ERROR_SUCCESS)
    {
        SysError(IDS_CANT_CREATE_TMPFILE, stageError, FALSE);
        return OPER_CANCEL;
    }
    const AString tmpName = GetAnsiString(UString(stage.Path().c_str()));

    TIndirectArray<CArchiveItem>* archiveItems = NULL;
    TIndirectArray<CUpdateInfo>* updateList = NULL;
    int ret = OPER_CANCEL;
    CMyComPtr<IInArchive> inArchive;

    try
    {
        CMyComPtr<IOutArchive> outArchive;
        UINT32 numItems = 0;
        if (isNewArchive)
        {
            // new
            if (!CreateObject(&IID_IOutArchive, (void**)&outArchive))
                throw OPER_CANCEL;

            // create an empty array
            archiveItems = new TIndirectArray<CArchiveItem>(1, 20, dtDelete);
            if (archiveItems == NULL)
            {
                Error(IDS_INSUFFICIENT_MEMORY);
                throw OPER_CANCEL;
            }
        }
        else
        {
            // adding items to an existing archive
            if (!OpenArchive(archiveName, &inArchive, password, FALSE, &original))
                throw OPER_CANCEL;

            // update
            CMyComPtr<IInArchive> archive2 = inArchive;
            if (archive2.QueryInterface(IID_IOutArchive, &outArchive) != S_OK)
            {
                Error(IDS_UPDATE_NOT_SUPPORTED);
                throw OPER_CANCEL;
            }

            // list the archive contents
            if (GetArchiveItemList(inArchive, &archiveItems, &numItems) == OPER_CANCEL)
                throw OPER_CANCEL;
        }

        // output stream
        CRetryableOutFileStream* outStreamSpec = new CRetryableOutFileStream(salamander->ProgressGetHWND());
        if (outStreamSpec == NULL)
        {
            Error(IDS_INSUFFICIENT_MEMORY);
            throw OPER_CANCEL;
        }
        CMyComPtr<IOutStream> outStream(outStreamSpec);

        const DWORD streamError = AttachMutationStage(stage, *outStreamSpec);
        if (streamError != ERROR_SUCCESS)
        {
            SysError(IDS_CANT_CREATE_TMPFILE, streamError, FALSE);
            throw OPER_CANCEL;
        }

        // Reject unrepresentable capacity before adding the two counts.
        if (fileList->Count < 0 || numItems > static_cast<UINT32>(INT_MAX - fileList->Count) ||
            (static_cast<UINT64>(numItems) + static_cast<UINT64>(fileList->Count)) * sizeof(CUpdateInfo*) > SIZE_MAX)
        {
            SysError(IDS_ERROR, ERROR_INVALID_DATA);
            throw OPER_CANCEL;
        }
        const int capacity = static_cast<int>(numItems) + fileList->Count;
        updateList = new TIndirectArray<CUpdateInfo>(capacity > 0 ? capacity : 1, 20, dtDelete);
        if (updateList == NULL || !updateList->IsGood())
        {
            Error(IDS_INSUFFICIENT_MEMORY);
            throw OPER_CANCEL;
        }

        // prepare a 'batch' for processing
        if (UpdateMakeUpdateList(fileList, archiveItems, updateList) == OPER_CANCEL)
            throw OPER_CANCEL;

        // process it
        CArchiveUpdateCallback* updateCallbackSpec = new CArchiveUpdateCallback(salamander->ProgressGetHWND());
        if (updateCallbackSpec == NULL)
        {
            Error(IDS_INSUFFICIENT_MEMORY);
            throw OPER_CANCEL;
        }
        CMyComPtr<IArchiveUpdateCallback> updateCallback(updateCallbackSpec);

        //    updateCallbackSpec->Init(fileList, archiveItems, updateList, passwordIsDefined, password);
        updateCallbackSpec->FileItems = fileList;
        updateCallbackSpec->ArchiveItems = archiveItems;
        updateCallbackSpec->UpdateList = updateList;

        updateCallbackSpec->PasswordIsDefined = passwordIsDefined;
        updateCallbackSpec->Password = password;
        updateCallbackSpec->AskPassword = passwordIsDefined;

        SetCompressionParams(outArchive, compressParams);

        // start update in a thread
        // this craziness is here because 7za.dll is multi-threaded and could not display our message boxes
        CUpdateParamObject upo;
        upo.Archive = outArchive;
        upo.Stream = outStream;
        upo.Count = updateList->Count;
        upo.Callback = updateCallback;

        HRESULT result = DoUpdate(salamander, &upo);

        ret = (result == E_ABORT) ? OPER_CANCEL : ((result == S_OK) ? OPER_OK : OPER_CONTINUE);

        outStream.Release();
        outArchive.Release();

        if (ret == OPER_OK)
        {
            const DWORD flushError = stage.Complete();
            if (flushError != ERROR_SUCCESS)
            {
                SysError(IDS_CANT_MOVE_TMPARCHIVE, flushError, FALSE, tmpName.Ptr());
                throw OPER_CANCEL;
            }
            if (!isNewArchive && inArchive->Close() != S_OK)
            {
                SysError(IDS_CANT_MOVE_TMPARCHIVE, ERROR_INVALID_DATA, FALSE, tmpName.Ptr());
                throw OPER_CANCEL;
            }

            const DWORD publicationError = isNewArchive ? stage.Publish(target.Ptr(), false) : original.Replace(stage);
            if (publicationError != ERROR_SUCCESS)
            {
                ReportMutationReplacementError(archiveName, tmpName.Ptr(), original, publicationError);
                throw OPER_CANCEL;
            }
        }
        else
        {
            if (ret == OPER_CANCEL)
                throw OPER_CANCEL;

            //      if (updateCallback.SystemError != 0) {
            //      }
            //      else {
            if (FAILED(result) && ((FACILITY_WIN32 << 16) == (result & 0x7FFF0000)))
            {
                // LastError encoded as HRESULT
                // Oddly, E_OUTOFMEMORY as 0x8007000EL prints as "Not enough storage is available to complete this operation"
                // even without truncating to 16 bits, while 0x80000002L prints as "Ran out of memory"
                SysError(IDS_7Z_FATAL_ERROR, (result == E_OUTOFMEMORY) ? 0x80000002L : (result & 0xFFFF), FALSE);
            }
            else
            {
                int id;

                if (inArchive)
                {
                    // Updating solid archives is supported since some 9.0x version
                    /*          NWindows::NCOM::CPropVariant propVariant;

          inArchive->GetArchiveProperty(kpidSolid, &propVariant);
          id = VARIANT_BOOLToBool(propVariant.boolVal) ? IDS_7Z_SOLID_UPDATE_UNSUP : IDS_7Z_UPDATE_UNKNOWN_ERROR;*/
                    id = IDS_7Z_UPDATE_UNKNOWN_ERROR;
                }
                else
                {
                    id = IDS_7Z_CREATE_UNKNOWN_ERROR;
                }
                Error(id, FALSE, result);
            }
            //      }
    
        }
    }
    catch (int e)
    {
        ret = e;
    }
    catch (const std::bad_alloc&)
    {
        Error(IDS_INSUFFICIENT_MEMORY);
        ret = OPER_CANCEL;
    }
    catch (...)
    {
        SysError(IDS_ERROR, ERROR_INVALID_DATA);
        ret = OPER_CANCEL;
    }

    delete archiveItems;
    delete updateList;

    const DWORD cleanupError = stage.Close();
    if (cleanupError != ERROR_SUCCESS)
    {
        SysError(IDS_CANT_MOVE_TMPARCHIVE, cleanupError, FALSE, tmpName.Ptr());
        ret = OPER_CANCEL;
    }

    return ret;
} /* C7zClient::Update */

// SPDX-License-Identifier: GPL-2.0-or-later
#include "precomp.h"
#include <cstdarg>
#include "wide_support.h"

namespace RenamerWide
{
thread_local const SalamanderSdk::UnicodeMenuServicesV2* HostServices = NULL;

BOOL ProcessPath::Resolve(const WCHAR* path, BOOL directory)
{
    if (DirectoryHandle != INVALID_HANDLE_VALUE) { SetLastError(ERROR_ALREADY_EXISTS); return FALSE; }
    std::wstring requested(path ? path : L"");
    if (requested.size() < MAX_PATH - 1)
    {
        Directory.swap(requested);
        return TRUE;
    }
    const auto api = ApiPath(requested.c_str());
    if (api.empty()) return FALSE;
    const HANDLE raw = CreateFileW(api.c_str(), FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE,
        NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (raw == INVALID_HANDLE_VALUE) return FALSE;
    const auto closeDirectory = [](void* handle)
    {
        const DWORD error = GetLastError();
        CloseHandle(handle);
        SetLastError(error);
    };
    std::unique_ptr<void, decltype(closeDirectory)> original(raw, closeDirectory);
    BY_HANDLE_FILE_INFORMATION first{}, second{};
    if (!GetFileInformationByHandle(raw, &first)) return FALSE;
    WCHAR buffer[32768];
    const DWORD count = GetShortPathNameW(api.c_str(), buffer, _countof(buffer));
    if (!count || count >= _countof(buffer)) return FALSE;
    std::wstring shorter(buffer, count);
    if (shorter.compare(0, 8, L"\\\\?\\UNC\\") == 0) shorter = L"\\\\" + shorter.substr(8);
    else if (shorter.compare(0, 4, L"\\\\?\\") == 0) shorter.erase(0, 4);
    if (shorter.size() >= MAX_PATH - 1)
    { SetLastError(ERROR_FILENAME_EXCED_RANGE); return FALSE; }
    const HANDLE check = CreateFileW(ApiPath(shorter.c_str()).c_str(), FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (check == INVALID_HANDLE_VALUE) return FALSE;
    std::unique_ptr<void, decltype(closeDirectory)> alias(check, closeDirectory);
    if (!GetFileInformationByHandle(check, &second)) return FALSE;
    if (!!(first.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != !!directory ||
        !!(second.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != !!directory ||
        (!first.nFileIndexHigh && !first.nFileIndexLow) || first.dwVolumeSerialNumber != second.dwVolumeSerialNumber ||
        first.nFileIndexHigh != second.nFileIndexHigh || first.nFileIndexLow != second.nFileIndexLow)
    { SetLastError(ERROR_NOT_SUPPORTED); return FALSE; }
    Directory.swap(shorter);
    DirectoryHandle = original.release();
    return TRUE;
}

BOOL DirectoryTraversal::Enter(const WCHAR* path)
{
    const auto api = ApiPath(path);
    if (api.empty()) return FALSE;
    const HANDLE directory = CreateFileW(api.c_str(), 0,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (directory == INVALID_HANDLE_VALUE) return FALSE;
    BY_HANDLE_FILE_INFORMATION info{};
    const BOOL read = GetFileInformationByHandle(directory, &info);
    const DWORD error = read ? ERROR_SUCCESS : GetLastError();
    CloseHandle(directory);
    if (!read) { SetLastError(error); return FALSE; }
    if (!(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || (!info.nFileIndexHigh && !info.nFileIndexLow))
    { SetLastError(ERROR_NOT_SUPPORTED); return FALSE; }
    for (const auto& ancestor : Ancestors)
        if (ancestor.Volume == info.dwVolumeSerialNumber && ancestor.High == info.nFileIndexHigh && ancestor.Low == info.nFileIndexLow)
        { SetLastError(ERROR_CIRCULAR_DEPENDENCY); return FALSE; }
    Ancestors.push_back({info.dwVolumeSerialNumber, info.nFileIndexHigh, info.nFileIndexLow});
    return TRUE;
}

BOOL TemporaryDirectory::Create(const WCHAR* parent)
{
    if (!Directory.empty()) { SetLastError(ERROR_ALREADY_EXISTS); return FALSE; }
    WCHAR buffer[32768];
    if (!parent)
    {
        const DWORD length = GetTempPathW(_countof(buffer), buffer);
        if (!length || length >= _countof(buffer)) return FALSE;
        parent = buffer;
    }
    std::wstring root(parent);
    if (root.size() > 3 && root.back() == L'\\') root.pop_back();
    if (root.empty() || root.size() > 32600 || ApiPath(root.c_str()).empty())
    { SetLastError(ERROR_INVALID_NAME); return FALSE; }
    static volatile LONG sequence = 0;
    for (unsigned attempt = 0; attempt < 1024; ++attempt)
    {
        WCHAR leaf[80];
        _snwprintf_s(leaf, _countof(leaf), _TRUNCATE, L"SAL-%lx-%lx-%lx.tmp",
            GetCurrentProcessId(), GetTickCount(), static_cast<DWORD>(InterlockedIncrement(&sequence)));
        std::wstring candidate = root + (root.back() == L'\\' ? L"" : L"\\") + leaf;
        if (CreateDirectoryW(ApiPath(candidate.c_str()).c_str(), NULL))
        {
            // Keep the newly created directory itself stable until cleanup:
            // other handles may read it, but cannot replace it or install a
            // reparse point while child files are written through this path.
            const HANDLE handle = CreateFileW(ApiPath(candidate.c_str()).c_str(), FILE_READ_ATTRIBUTES,
                FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
            if (handle == INVALID_HANDLE_VALUE) return FALSE;
            BY_HANDLE_FILE_INFORMATION info{};
            const BOOL identified = GetFileInformationByHandle(handle, &info);
            const DWORD error = identified ? ERROR_CANT_ACCESS_FILE : GetLastError();
            if (!identified || !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
                (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
            {
                CloseHandle(handle);
                SetLastError(error);
                return FALSE;
            }
            Directory.swap(candidate);
            DirectoryHandle = handle;
            return TRUE;
        }
        const DWORD error = GetLastError();
        if (error != ERROR_ALREADY_EXISTS && error != ERROR_FILE_EXISTS) return FALSE;
    }
    SetLastError(ERROR_ALREADY_EXISTS);
    return FALSE;
}

void TemporaryDirectory::Reset() noexcept
{
    const DWORD error = GetLastError();
    try
    {
        if (!Directory.empty())
        {
            const auto api = ApiPath(Directory.c_str());
            BY_HANDLE_FILE_INFORMATION info{};
            const BOOL owned = DirectoryHandle != INVALID_HANDLE_VALUE &&
                GetFileInformationByHandle(DirectoryHandle, &info) && (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
                !(info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT);
            if (owned)
            {
                // Only the three names created by this component. Unexpected
                // editor backups or a replaced directory are retained.
                for (const WCHAR* leaf : {L"list.txt", L"stdout", L"stderr"})
                    DeleteFileW(ApiPath(File(leaf).c_str()).c_str());
            }
            if (DirectoryHandle != INVALID_HANDLE_VALUE) CloseHandle(DirectoryHandle);
            DirectoryHandle = INVALID_HANDLE_VALUE;
            if (owned) RemoveDirectoryW(api.c_str());
            Directory.clear();
        }
    }
    catch (...)
    {
        if (DirectoryHandle != INVALID_HANDLE_VALUE) CloseHandle(DirectoryHandle);
        DirectoryHandle = INVALID_HANDLE_VALUE;
        Directory.clear();
    }
    SetLastError(error);
}

BOOL EncodeText(const std::wstring& text, TextEncoding encoding, std::string& bytes)
{
    if (text.size() >= INT_MAX / sizeof(WCHAR) || text.find(L'\0') != std::wstring::npos)
        return FALSE;
    std::string result;
    if (encoding == TextEncoding::Utf16LE)
    {
        result.assign("\xff\xfe", 2);
        result.append(reinterpret_cast<const char*>(text.data()), text.size() * sizeof(WCHAR));
    }
    else
    {
        const UINT codepage = encoding == TextEncoding::Utf8 ? CP_UTF8 : CP_ACP;
        const DWORD flags = codepage == CP_UTF8 ? WC_ERR_INVALID_CHARS : 0;
        const int units = static_cast<int>(text.size());
        const int count = units ? WideCharToMultiByte(codepage, flags, text.data(), units, NULL, 0, NULL, NULL) : 0;
        if (units && count <= 0) return FALSE;
        result.resize(count);
        if (count && WideCharToMultiByte(codepage, flags, text.data(), units, &result[0], count, NULL, NULL) != count)
            return FALSE;
        // ACP is retained for existing filters only when the roundtrip is exact.
        std::wstring roundtrip;
        if (!DecodeText(result.data(), result.size(), encoding, roundtrip) || roundtrip != text)
            return FALSE;
    }
    bytes.swap(result);
    return TRUE;
}

BOOL DecodeText(const char* bytes, size_t length, TextEncoding encoding, std::wstring& text)
{
    if ((!bytes && length) || length >= INT_MAX / sizeof(WCHAR)) return FALSE;
    std::wstring result;
    if (length >= 2 && static_cast<BYTE>(bytes[0]) == 0xff && static_cast<BYTE>(bytes[1]) == 0xfe)
    {
        bytes += 2; length -= 2;
        encoding = TextEncoding::Utf16LE;
    }
    else if (length >= 3 && memcmp(bytes, "\xef\xbb\xbf", 3) == 0)
    {
        bytes += 3; length -= 3;
        encoding = TextEncoding::Utf8;
    }
    if (encoding == TextEncoding::Utf16LE)
    {
        if (length % sizeof(WCHAR)) return FALSE;
        result.resize(length / sizeof(WCHAR));
        if (length) memcpy(&result[0], bytes, length);
    }
    else if (length)
    {
        const UINT codepage = encoding == TextEncoding::Utf8 ? CP_UTF8 : CP_ACP;
        const int count = MultiByteToWideChar(codepage, MB_ERR_INVALID_CHARS, bytes, static_cast<int>(length), NULL, 0);
        if (count <= 0) return FALSE;
        result.resize(count);
        if (MultiByteToWideChar(codepage, MB_ERR_INVALID_CHARS, bytes, static_cast<int>(length), &result[0], count) != count)
            return FALSE;
    }
    if (result.find(L'\0') != std::wstring::npos) return FALSE;
    text.swap(result);
    return TRUE;
}

BOOL ReadManualBytes(HWND edit, BOOL forEditor, std::string& bytes, TextEncoding& encoding)
{
    if (!IsWindowUnicode(edit)) return FALSE;
    const int length = GetWindowTextLengthW(edit);
    if (length < 0 || length >= INT_MAX / sizeof(WCHAR)) return FALSE;
    std::wstring text(static_cast<size_t>(length) + 1, 0);
    if (GetWindowTextW(edit, &text[0], length + 1) != length) return FALSE;
    text.resize(length);
    if (forEditor)
    {
        // Give the editor an explicit Unicode format even for an initially
        // ASCII list. Otherwise adding a CJK name in the default editor could
        // save UTF-8 without a BOM and be misread as the old ACP on import.
        encoding = TextEncoding::Utf16LE;
        return EncodeText(text, encoding, bytes);
    }
    encoding = TextEncoding::Legacy;
    if (EncodeText(text, encoding, bytes)) return TRUE;
    encoding = TextEncoding::Utf8;
    return EncodeText(text, encoding, bytes);
}

BOOL SetManualBytes(HWND edit, const char* bytes, size_t length, TextEncoding encoding, BOOL undo)
{
    std::wstring text;
    if (!IsWindowUnicode(edit) || !DecodeText(bytes, length, encoding, text) ||
        text.size() > static_cast<size_t>(SendMessageW(edit, EM_GETLIMITTEXT, 0, 0))) return FALSE;
    std::wstring check(text.size() + 1, 0);
    SendMessageW(edit, EM_SETSEL, 0, -1);
    SendMessageW(edit, EM_REPLACESEL, undo, reinterpret_cast<LPARAM>(text.c_str()));
    return GetWindowTextW(edit, &check[0], static_cast<int>(check.size())) == static_cast<int>(text.size()) &&
        wmemcmp(check.data(), text.data(), text.size()) == 0;
}

std::wstring FromAnsi(const char* text)
{
    const int units = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, text, -1, NULL, 0);
    if (units <= 0) return std::wstring();
    std::wstring result(units, 0);
    MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, text, -1, &result[0], units);
    result.resize(units - 1);
    return result;
}
BOOL LoadString(HKEY key, const char* name, std::wstring& value, CSalamanderRegistryAbstract* registry)
{
    const std::string wideKey = std::string(name) + ".UTF16.v1";
    DWORD bytes = 0;
    if (!registry->GetSize(key, wideKey.c_str(), REG_BINARY, bytes) || bytes < sizeof(WCHAR) ||
        bytes > 32768 * sizeof(WCHAR) || bytes % sizeof(WCHAR)) return FALSE;
    std::wstring input(bytes / sizeof(WCHAR), 0);
    if (!registry->GetValue(key, wideKey.c_str(), REG_BINARY, &input[0], bytes) ||
        input.back() != 0 || wcslen(input.c_str()) != input.size() - 1) return FALSE;
    input.pop_back();
    value.swap(input);
    return TRUE;
}
BOOL SaveString(HKEY key, const char* name, const std::wstring& value, CSalamanderRegistryAbstract* registry)
{
    if (value.size() >= 32768) return FALSE;
    const std::string wideKey = std::string(name) + ".UTF16.v1";
    return registry->SetValue(key, wideKey.c_str(), REG_BINARY, value.c_str(),
                               static_cast<DWORD>((value.size() + 1) * sizeof(WCHAR)));
}
BOOL ToLegacy(const std::wstring& value, char* buffer, size_t capacity)
{
    const int bytes = WideCharToMultiByte(CP_ACP, 0, value.c_str(), -1, NULL, 0, NULL, NULL);
    if (bytes <= 0 || static_cast<size_t>(bytes) > capacity) return FALSE;
    std::string text(bytes, 0);
    if (WideCharToMultiByte(CP_ACP, 0, value.c_str(), -1, &text[0], bytes, NULL, NULL) != bytes ||
        FromAnsi(text.c_str()) != value) return FALSE;
    memcpy(buffer, text.data(), bytes);
    return TRUE;
}
void LoadHistory(HKEY key, const char* pattern, char** legacy, std::vector<std::wstring>& history,
                  CSalamanderRegistryAbstract* registry)
{
    std::lock_guard<std::mutex> guard(WideHistoryMutex);
    history.clear();
    for (int i = 0; i < MAX_HISTORY_ENTRIES; ++i)
    {
        char name[100];
        ::SalPrintf(name, _countof(name), pattern, i);
        std::wstring value;
        if (!LoadString(key, name, value, registry))
        {
            if (!legacy[i]) break;
            value = FromAnsi(legacy[i]);
        }
        history.push_back(value);
    }
}
void SaveHistory(HKEY key, const char* pattern, const std::vector<std::wstring>& history,
                  CSalamanderRegistryAbstract* registry)
{
    std::lock_guard<std::mutex> guard(WideHistoryMutex);
    for (int i = 0; i < MAX_HISTORY_ENTRIES; ++i)
    {
        char name[100];
        ::SalPrintf(name, _countof(name), pattern, i);
        if (static_cast<size_t>(i) < history.size())
        {
            SaveString(key, name, history[i], registry);
            std::vector<char> legacy(4 * 32768);
            if (ToLegacy(history[i], legacy.data(), legacy.size()))
                registry->SetValue(key, name, REG_SZ, legacy.data(), -1);
            else registry->DeleteValue(key, name);
        }
        else
        {
            registry->DeleteValue(key, name);
            const std::string wideKey = std::string(name) + ".UTF16.v1";
            registry->DeleteValue(key, wideKey.c_str());
        }
    }
}
std::wstring ApiPath(const WCHAR* path)
{
    std::wstring result;
    DWORD error;
    if (!Salamander::TryMakeExtendedLengthPath(path, result, error))
        SetLastError(error);
    return result;
}
BOOL CutDirectory(WCHAR* path)
{
    const size_t length = wcslen(path);
    if (length == 3 && path[1] == L':') return FALSE;
    WCHAR* last = wcsrchr(path, L'\\');
    if (!last) return FALSE;
    if (last == path + 2 && path[1] == L':') last[1] = 0;
    else *last = 0;
    return TRUE;
}
BOOL PathAppend(WCHAR* path, const WCHAR* part, int capacity)
{
    const size_t length = wcslen(path), extra = wcslen(part);
    const bool slash = length && path[length - 1] != L'\\';
    if (length + extra + slash >= static_cast<size_t>(capacity)) return FALSE;
    if (slash) path[length] = L'\\';
    wmemcpy(path + length + slash, part, extra + 1);
    return TRUE;
}
static size_t RootLength(const WCHAR* path)
{
    if (path[0] && path[1] == L':' && path[2] == L'\\') return 3;
    if (path[0] == L'\\' && path[1] == L'\\')
    {
        const WCHAR* share = wcschr(path + 2, L'\\');
        if (!share) return 0;
        const WCHAR* end = wcschr(share + 1, L'\\');
        return end ? end - path + 1 : wcslen(path);
    }
    return 0;
}
BOOL SameRoot(const WCHAR* a, const WCHAR* b)
{
    const size_t na = RootLength(a), nb = RootLength(b);
    return na && na == nb && CompareStringOrdinal(a, static_cast<int>(na), b, static_cast<int>(nb), TRUE) == CSTR_EQUAL;
}
DWORD Attributes(const WCHAR* path)
{
    const auto api = ApiPath(path);
    return api.empty() ? INVALID_FILE_ATTRIBUTES : GetFileAttributesW(api.c_str());
}
BOOL ClearReadOnly(const WCHAR* path)
{
    const auto api = ApiPath(path);
    if (api.empty()) return FALSE;
    const DWORD attr = GetFileAttributesW(api.c_str());
    return attr != INVALID_FILE_ATTRIBUTES &&
        (!(attr & FILE_ATTRIBUTE_READONLY) || SetFileAttributesW(api.c_str(), attr & ~FILE_ATTRIBUTE_READONLY));
}
BOOL Move(const WCHAR* source, const WCHAR* target, DWORD* error)
{
    const auto from = ApiPath(source), to = ApiPath(target);
    const BOOL moved = !from.empty() && !to.empty() && MoveFileExW(from.c_str(), to.c_str(), 0);
    const DWORD result = moved ? ERROR_SUCCESS : GetLastError();
    if (error) *error = result;
    SetLastError(result);
    return moved;
}
BOOL RemoveDir(const WCHAR* path)
{
    const auto api = ApiPath(path);
    return !api.empty() && RemoveDirectoryW(api.c_str());
}
int CompareNames(const WCHAR* a, size_t na, const WCHAR* b, size_t nb, BOOL ignoreCase)
{
    if (HostServices && HostServices->CompareNamesW)
        return HostServices->CompareNamesW(a, static_cast<DWORD>(na), b, static_cast<DWORD>(nb), ignoreCase);
    if (!na || !nb) return (na > 0) - (nb > 0);
    return CompareStringOrdinal(a, static_cast<int>(na), b, static_cast<int>(nb), ignoreCase) - CSTR_EQUAL;
}
int SalPrintf(WCHAR* buffer, unsigned capacity, const WCHAR* format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    const int count = _vsnwprintf_s(buffer, capacity, _TRUNCATE, format, arguments);
    va_end(arguments);
    return count;
}
const WCHAR* StrQChr(const WCHAR* start, const WCHAR* end, WCHAR quote, WCHAR separator)
{
    BOOL quoted = FALSE;
    while (start < end)
    {
        if (*start == quote)
            quoted = !quoted;
        if (*start == separator && !quoted)
            break;
        ++start;
    }
    return start;
}
BOOL IsValidInt(const WCHAR* begin, const WCHAR* end, BOOL isSigned)
{
    if (begin < end && isSigned && *begin == L'-') ++begin;
    if (begin == end) return FALSE;
    while (begin < end)
        if (!IsDigit(*begin++)) return FALSE;
    return TRUE;
}
BOOL IsValidFloat(const WCHAR* begin, const WCHAR* end)
{
    if (begin < end && *begin == L'-') ++begin;
    if (begin == end || (end - begin == 1 && *begin == L'.')) return FALSE;
    while (begin < end && IsDigit(*begin)) ++begin;
    if (begin < end && *begin++ != L'.') return FALSE;
    while (begin < end)
        if (!IsDigit(*begin++)) return FALSE;
    return TRUE;
}
}

static bool LegacyName(const WCHAR* name, std::string& bytes)
{
    const int size = WideCharToMultiByte(CP_ACP, 0, name, -1, NULL, 0, NULL, NULL);
    if (size <= 0) return false;
    bytes.resize(size);
    if (WideCharToMultiByte(CP_ACP, 0, name, -1, &bytes[0], size, NULL, NULL) != size)
        return false;
    return RenamerWide::FromAnsi(bytes.c_str()) == name;
}

BOOL FileError(HWND parent, const WCHAR* fileName, int error,
               BOOL retry, BOOL* skip, BOOL* skipAll, int title)
{
    const DWORD winError = GetLastError();
    if (skipAll && *skipAll)
    {
        if (skip) *skip = TRUE;
        return FALSE;
    }
    if (!RenamerWide::HostServices)
    {
        std::string legacy;
        if (LegacyName(fileName, legacy))
        {
            SetLastError(winError);
            return FileError(parent, legacy.c_str(), error, retry, skip, skipAll, title);
        }
        const std::wstring message = RenamerWide::FromAnsi(LoadStr(error)) + L"\r\n" + fileName;
        MessageBoxW(parent, message.c_str(), RenamerWide::FromAnsi(LoadStr(title)).c_str(), MB_OK | MB_ICONERROR);
        if (skip) *skip = FALSE;
        return FALSE;
    }
    char description[1024];
    lstrcpynA(description, LoadStr(error), _countof(description));
    const size_t length = strlen(description);
    if (winError) SG->GetErrorText(winError, description + length, static_cast<int>(_countof(description) - length));
    const DWORD buttons = retry ? (skip ? BUTTONS_RETRYSKIPCANCEL : BUTTONS_RETRYCANCEL) :
        (skip ? BUTTONS_SKIPCANCEL : BUTTONS_OK);
    const int result = RenamerWide::HostServices->DialogErrorW(parent, buttons, fileName, description, LoadStr(title));
    if (result == DIALOG_RETRY) return TRUE;
    if (result == DIALOG_SKIPALL && skipAll) *skipAll = TRUE;
    if (skip) *skip = result == DIALOG_SKIP || result == DIALOG_SKIPALL;
    return FALSE;
}

static void FileDataW(const WCHAR* name, char (&buffer)[200])
{
    const auto path = RenamerWide::ApiPath(name);
    WIN32_FIND_DATAW data{};
    const HANDLE find = path.empty() ? INVALID_HANDLE_VALUE : FindFirstFileW(path.c_str(), &data);
    buffer[0] = 0;
    if (find == INVALID_HANDLE_VALUE) return;
    FindClose(find);
    FILETIME local{};
    SYSTEMTIME time{};
    FileTimeToLocalFileTime(&data.ftLastWriteTime, &local);
    FileTimeToSystemTime(&local, &time);
    char date[50]{}, clock[50]{}, size[50]{};
    GetDateFormatA(LOCALE_USER_DEFAULT, DATE_SHORTDATE, &time, NULL, date, _countof(date));
    GetTimeFormatA(LOCALE_USER_DEFAULT, 0, &time, NULL, clock, _countof(clock));
    if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) lstrcpynA(size, LoadStr(IDS_DIRTEXT), _countof(size));
    else SG->NumberToStr(size, CQuadWord(data.nFileSizeLow, data.nFileSizeHigh));
    SalPrintf(buffer, _countof(buffer), "%s, %s, %s", size, date, clock);
}

BOOL FileOverwrite(HWND parent, const WCHAR* target, const WCHAR* targetData,
                   const WCHAR* source, const WCHAR* sourceData, DWORD attr,
                   int question, int title, BOOL* skip, DWORD* silent)
{
    if (!RenamerWide::HostServices)
    {
        std::string first, second;
        if (LegacyName(target, first) && LegacyName(source, second))
            return FileOverwrite(parent, first.c_str(), NULL, second.c_str(), NULL, attr, question, title, skip, silent);
        SetLastError(ERROR_NOT_SUPPORTED);
        return FileError(parent, target, IDS_OVERWRITEERROR, FALSE, skip, NULL, IDS_ERROR);
    }
    char firstData[200], secondData[200];
    FileDataW(target, firstData);
    FileDataW(source, secondData);
    if (!silent || !(*silent & SILENT_OVERWRITE_FILE_EXIST))
    {
        if (silent && (*silent & SILENT_SKIP_FILE_EXIST)) { if (skip) *skip = TRUE; return FALSE; }
        const int result = RenamerWide::HostServices->DialogOverwriteW(parent,
            skip ? BUTTONS_YESALLSKIPCANCEL : BUTTONS_YESNOCANCEL, target, firstData, source, secondData);
        if (result == DIALOG_ALL && silent) *silent |= SILENT_OVERWRITE_FILE_EXIST;
        if (result != DIALOG_YES && result != DIALOG_ALL)
        {
            if (result == DIALOG_SKIPALL && silent) *silent |= SILENT_SKIP_FILE_EXIST;
            if (skip) *skip = result == DIALOG_SKIP || result == DIALOG_SKIPALL;
            return FALSE;
        }
    }
    if (attr == INVALID_FILE_ATTRIBUTES) attr = RenamerWide::Attributes(target);
    if (!(attr & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) ||
        (silent && (*silent & SILENT_OVERWRITE_FILE_SYSHID))) return TRUE;
    if (silent && (*silent & SILENT_SKIP_FILE_SYSHID)) { if (skip) *skip = TRUE; return FALSE; }
    const int result = RenamerWide::HostServices->DialogQuestionW(parent,
        skip ? BUTTONS_YESALLSKIPCANCEL : BUTTONS_YESNOCANCEL, target, LoadStr(question), LoadStr(title));
    if (result == DIALOG_ALL && silent) *silent |= SILENT_OVERWRITE_FILE_SYSHID;
    if (result == DIALOG_YES || result == DIALOG_ALL) return TRUE;
    if (result == DIALOG_SKIPALL && silent) *silent |= SILENT_SKIP_FILE_SYSHID;
    if (skip) *skip = result == DIALOG_SKIP || result == DIALOG_SKIPALL;
    return FALSE;
}

int CutTrailingDots(WCHAR* name, int length, CRenameSpec spec)
{
    std::wstring result;
    for (int start = 0; start < length;)
    {
        int end = start;
        while (end < length && name[end] != L'\\') ++end;
        int trimmed = end;
        while (trimmed > start && name[trimmed - 1] == L'.') --trimmed;
        result.append(name + start, trimmed - start);
        if (end < length) result += L'\\';
        start = end + 1;
    }
    wmemcpy(name, result.c_str(), result.size() + 1);
    return static_cast<int>(result.size());
}

BOOL ValidateFileName(const WCHAR* name, int length, CRenameSpec spec, BOOL* skip, BOOL* skipAll)
{
    if (!name || length <= 0 || length >= 32768 ||
        spec < rsFileName || spec > rsFullPath)
        return FALSE;
    // Validate the same components that the legacy script subsequently trims.
    std::wstring value(name, length);
    value.resize(CutTrailingDots(&value[0], length, spec));
    std::wstring absolute = spec == rsFullPath ? value : L"C:\\" + value;
    if (spec == rsFileName && value.find(L'\\') != std::wstring::npos) absolute.clear();
    std::wstring api;
    DWORD error;
    bool valid = Salamander::TryMakeExtendedLengthPath(absolute.c_str(), api, error);
    size_t begin = 3;
    if (absolute.size() >= 2 && absolute[0] == L'\\' && absolute[1] == L'\\')
    {
        const size_t serverEnd = absolute.find(L'\\', 2);
        const size_t shareEnd = serverEnd == std::wstring::npos ? serverEnd : absolute.find(L'\\', serverEnd + 1);
        begin = shareEnd == std::wstring::npos ? absolute.size() : shareEnd + 1;
    }
    valid = valid && begin < absolute.size() && absolute.back() != L'\\';
    while (valid && begin < absolute.size())
    {
        size_t end = absolute.find(L'\\', begin);
        if (end == std::wstring::npos) end = absolute.size();
        std::wstring part = absolute.substr(begin, end - begin);
        valid = !part.empty() && part.size() <= 255 && part.back() != L' ';
        for (WCHAR c : part)
            if (c < 32 || wcschr(L"<>:\"/|?*", c)) valid = false;
        const size_t dot = part.find(L'.');
        const auto stem = part.substr(0, dot);
        if (_wcsicmp(stem.c_str(), L"CON") == 0 || _wcsicmp(stem.c_str(), L"PRN") == 0 ||
            _wcsicmp(stem.c_str(), L"AUX") == 0 || _wcsicmp(stem.c_str(), L"NUL") == 0 ||
            (stem.size() == 4 && stem[3] >= L'1' && stem[3] <= L'9' &&
             (_wcsnicmp(stem.c_str(), L"COM", 3) == 0 || _wcsnicmp(stem.c_str(), L"LPT", 3) == 0))) valid = false;
        begin = end + 1;
    }
    valid = valid && !value.empty();
    if (valid) return TRUE;
    SetLastError(ERROR_SUCCESS);
    const int message = spec == rsFileName ? IDS_NOTVALID_FILENAME :
        spec == rsRelativePath ? IDS_NOTVALID_RELATIVEPATH : IDS_NOTVALID_FULLPATH;
    return skip && FileError(GetParent(), name, message, FALSE, skip, skipAll, IDS_ERROR);
}

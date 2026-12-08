// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "win32_long_directory.h"
#include "legacy_disk_name_safety.h"
#include "win32_unicode_primary_panel.h"
#include "debug_focused_copy_trace.h"

#include <windows.h>
#include <string>
#include <string_view>
#include <cwchar>
#include <vector>
#include <unordered_map>
#include <utility>

namespace Salamander
{
// Equality after ANSI -> UTF-16 conversion is stricter than merely
// checking for '?' substitution: Windows ACP best-fit can silently map
// different Unicode characters to existing ASCII/ANSI bytes.
inline bool IsExactAnsiName(const char* ansiName, const wchar_t* originalName)
{
    if (ansiName == nullptr || originalName == nullptr || *ansiName == '\0')
        return false;

    const int units = MultiByteToWideChar(CP_ACP, 0, ansiName, -1,
                                          nullptr, 0);
    if (units <= 0)
        return false;

    std::wstring roundTrip(static_cast<std::size_t>(units), L'\0');
    if (MultiByteToWideChar(CP_ACP, 0, ansiName, -1,
                            &roundTrip[0], units) != units)
        return false;

    return wcscmp(roundTrip.c_str(), originalName) == 0;
}

// A legacy ANSI panel name is not necessarily a unique filesystem identity.
// Resolve only when precisely one real UTF-16 directory entry maps to it.
enum class UnicodePanelNameResult
{
    Unique,
    NotFound,
    Ambiguous,
    Error
};

inline UnicodePanelNameResult ResolveUnicodePanelFileName(
    const wchar_t* absoluteDirectory,
    const char* legacyName,
    std::wstring& originalName,
    DWORD& error)
{
    originalName.clear();
    error = ERROR_INVALID_PARAMETER;
    if (absoluteDirectory == nullptr || legacyName == nullptr ||
        *legacyName == '\0')
        return UnicodePanelNameResult::Error;

    std::vector<LongDirectoryEntry> entries;
    if (!TryEnumerateLongDirectory(absoluteDirectory, entries, error))
        return UnicodePanelNameResult::Error;

    for (const LongDirectoryEntry& entry : entries)
    {
        const int bytes = WideCharToMultiByte(CP_ACP, 0, entry.name.c_str(),
                                               -1, nullptr, 0, nullptr, nullptr);
        if (bytes == 0)
        {
            error = GetLastError();
            originalName.clear();
            return UnicodePanelNameResult::Error;
        }

        std::string encoded(static_cast<std::size_t>(bytes), '\0');
        if (WideCharToMultiByte(CP_ACP, 0, entry.name.c_str(),
                                -1, &encoded[0], bytes, nullptr, nullptr) != bytes)
        {
            error = GetLastError();
            originalName.clear();
            return UnicodePanelNameResult::Error;
        }
        encoded.pop_back();
        if (encoded != legacyName)
            continue;

        if (!originalName.empty())
        {
            originalName.clear();
            error = ERROR_DUP_NAME;
            return UnicodePanelNameResult::Ambiguous;
        }
        originalName = entry.name;
    }

    error = ERROR_SUCCESS;
    return originalName.empty()
               ? UnicodePanelNameResult::NotFound
               : UnicodePanelNameResult::Unique;
}

// Snapshot of original names for one disk directory. It must be cleared
// whenever the panel changes directories or refreshes its listing. Keys
// are legacy ACP aliases; an empty value denotes an identity collision.
class UnicodePanelNameCache
{
public:
    void Clear()
    {
        names_.clear();
        rowNames_.Clear();
        complete_ = false;
    }

    // Called only for rows created by the same W enumeration record.
    // The key is the independent heap allocation of CFileData::Name;
    // it is stable when panel rows are reordered during sorting.
    void RecordRow(const char* allocatedName, const wchar_t* originalName)
    {
        rowNames_.Record(allocatedName, originalName);
    }

    bool TryGetRow(const char* allocatedName, std::wstring& originalName) const
    {
        return rowNames_.TryGet(allocatedName, originalName);
    }

    bool Load(const wchar_t* absoluteDirectory, DWORD& error)
    {
        // Preserve per-row W identities already recorded while populating
        // the current panel. Only the compatibility alias index is rebuilt.
        names_.clear();
        complete_ = false;
        std::vector<LongDirectoryEntry> entries;
        if (!TryEnumerateLongDirectory(absoluteDirectory, entries, error))
            return false;

        for (const LongDirectoryEntry& entry : entries)
        {
            const int byteCount = WideCharToMultiByte(CP_ACP, 0,
                entry.name.c_str(), -1, nullptr, 0, nullptr, nullptr);
            if (byteCount == 0)
            {
                error = GetLastError();
                Clear();
                return false;
            }

            std::string alias(static_cast<std::size_t>(byteCount), '\0');
            if (WideCharToMultiByte(CP_ACP, 0, entry.name.c_str(),
                                    -1, &alias[0], byteCount,
                                    nullptr, nullptr) != byteCount)
            {
                error = GetLastError();
                Clear();
                return false;
            }
            alias.pop_back();

            // Preserve the real name separately from the plugin-visible
            // CFileData. Distinct Unicode names may share an ANSI alias.
            // A non-round-tripping alias is never safe for ANSI I/O, even
            // if its bytes contain no replacement question mark.
            const bool exact = IsExactAnsiName(alias.c_str(), entry.name.c_str());
            const auto inserted = names_.emplace(
                std::move(alias), CachedName{entry.name, exact});
            if (!inserted.second)
            {
                inserted.first->second.original.clear();
                inserted.first->second.exactAnsiIdentity = false;
            }
        }

        complete_ = true;
        error = ERROR_SUCCESS;
        return true;
    }

    // Read-only display/export may recover uniquely identified originals.
    bool TryGet(const char* legacyName, std::wstring& result) const
    {
        result.clear();
        if (!complete_ || legacyName == nullptr)
            return false;

        const auto found = names_.find(legacyName);
        if (found == names_.end() || found->second.original.empty())
            return false;

        result = found->second.original;
        return true;
    }

    // Draw/export UTF-16 only when ANSI representation loses information.
    bool TryGetLossy(const char* legacyName, std::wstring& result) const
    {
        result.clear();
        if (!complete_ || legacyName == nullptr)
            return false;

        const auto found = names_.find(legacyName);
        if (found == names_.end() ||
            found->second.original.empty() ||
            found->second.exactAnsiIdentity)
            return false;

        result = found->second.original;
        return true;
    }

    // Unavailable snapshots, missing entries, collisions, '?' replacements
    // and best-fit mappings ALL fail closed at legacy disk-operation entry.
    bool IsUnsafeAnsiName(const char* legacyName) const
    {
        if (!complete_ || legacyName == nullptr ||
            Salamander::IsLossyAnsiDiskName(legacyName))
            return true;

        const auto found = names_.find(legacyName);
        return found == names_.end() ||
               found->second.original.empty() ||
               !found->second.exactAnsiIdentity;
    }

private:
    struct CachedName
    {
        std::wstring original;
        bool exactAnsiIdentity;
    };

    std::unordered_map<std::string, CachedName> names_;
    UnicodePanelRowIdentities rowNames_;
    bool complete_ = false;
};

// Strict conversion for legacy ANSI panel directories; it cannot recover
// Unicode characters already lost from a directory path.
inline bool TryGetUnicodePanelDirectory(const char* ansiDirectory,
                                       std::wstring& unicodeDirectory)
{
    unicodeDirectory.clear();
    if (ansiDirectory == nullptr)
        return false;
    const int chars = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS,
                                          ansiDirectory, -1, nullptr, 0);
    if (chars <= 1)
        return false;
    unicodeDirectory.resize(static_cast<std::size_t>(chars));
    if (MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, ansiDirectory,
                            -1, &unicodeDirectory[0], chars) != chars)
    {
        unicodeDirectory.clear();
        return false;
    }
    unicodeDirectory.pop_back();
    return true;
}

inline bool TryMakeExactAnsiPanelPath(const std::wstring& path, std::string& ansi)
{
    ansi.clear();
    if (path.empty() || path.find(L'\0') != std::wstring::npos)
        return false;

    // CP_ACP can be UTF-8, which does not accept WC_NO_BEST_FIT_CHARS.
    const int bytes = WideCharToMultiByte(CP_ACP, 0, path.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (bytes <= 1)
        return false;
    std::string encoded(static_cast<std::size_t>(bytes), '\0');
    if (WideCharToMultiByte(CP_ACP, 0, path.c_str(), -1, encoded.data(), bytes, nullptr, nullptr) != bytes ||
        !IsExactAnsiName(encoded.c_str(), path.c_str()))
        return false;
    encoded.pop_back();
    ansi.swap(encoded);
    return true;
}

// Bridge a non-ACP disk directory to the existing ANSI panel stack
// only when Windows supplies a real, exactly representable DOS short path.
// The displayed/written filesystem identity remains the caller's original W
// path. Do not create aliases, junctions or substitute best-fit characters.
// On volumes without 8.3 names this deliberately fails closed.
inline bool TryGetVerifiedAnsiShortDirectoryPath(
    const std::wstring& directory, std::string& ansiPath)
{
    ansiPath.clear();
    if (directory.empty())
        return false;

    // The original name can exceed MAX_PATH even if its DOS alias does not.
    // Query and verify the original through the extended Win32 namespace.
    std::wstring originalPath = directory;
    if (directory.size() >= MAX_PATH - 2)
    {
        DWORD error;
        if (!TryMakeExtendedLengthPath(directory.c_str(), originalPath, error))
            return false;
    }
    const DWORD required = GetShortPathNameW(originalPath.c_str(), nullptr, 0);
    if (required < 2 || required > MAX_PATH + 8)
        return false;
    std::wstring shortPath(required, L'\0');
    const DWORD written = GetShortPathNameW(
        originalPath.c_str(), shortPath.data(), required);
    if (written == 0 || written >= required)
        return false;
    shortPath.resize(written);

    // Windows may retain the extended prefix on the returned short name.
    // Legacy callers require an ordinary drive or UNC path, not a device path.
    if (shortPath.compare(0, 8, L"\\\\?\\UNC\\") == 0)
        shortPath.replace(0, 8, L"\\\\");
    else if (shortPath.compare(0, 4, L"\\\\?\\") == 0)
        shortPath.erase(0, 4);
    if (shortPath.size() >= MAX_PATH - 2)
        return false;
    std::wstring validated;
    DWORD error;
    if (!TryMakeExtendedLengthPath(shortPath.c_str(), validated, error))
        return false;

    std::string candidate;
    if (!TryMakeExactAnsiPanelPath(shortPath, candidate) ||
        candidate.size() >= MAX_PATH - 2)
        return false;

    // Guard against races, reused DOS aliases, links and another volume.
    // The same identity must be observable through both names at this point.
    const auto readDirectoryIdentity = [](const wchar_t* path,
                                          BY_HANDLE_FILE_INFORMATION& info) {
        HANDLE handle = CreateFileW(
            path, FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            nullptr, OPEN_EXISTING,
            FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
            nullptr);
        if (handle == INVALID_HANDLE_VALUE)
            return false;
        const bool ok = GetFileInformationByHandle(handle, &info) != FALSE;
        CloseHandle(handle);
        return ok && (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0 &&
                    (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0;
    };
    BY_HANDLE_FILE_INFORMATION original{}, abbreviated{};
    if (!readDirectoryIdentity(originalPath.c_str(), original) ||
        !readDirectoryIdentity(shortPath.c_str(), abbreviated) ||
        original.dwVolumeSerialNumber != abbreviated.dwVolumeSerialNumber ||
        original.nFileIndexHigh != abbreviated.nFileIndexHigh ||
        original.nFileIndexLow != abbreviated.nFileIndexLow)
        return false;

    ansiPath.swap(candidate);
    return true;
}

inline bool UnicodePanelPathAffected(std::wstring_view changed, std::wstring_view panel,
                                     bool includeSubdirectories)
{
    if (!changed.empty() && changed.back() == L'\\')
        changed.remove_suffix(1);
    if (!panel.empty() && panel.back() == L'\\')
        panel.remove_suffix(1);
    if (changed.empty() || panel.empty())
        return false;

    const auto equals = [](std::wstring_view first, std::wstring_view second) {
        return first.size() == second.size() &&
            CompareStringOrdinal(first.data(), static_cast<int>(first.size()),
                                 second.data(), static_cast<int>(second.size()), TRUE) == CSTR_EQUAL;
    };
    if (equals(changed, panel))
        return true;
    if (includeSubdirectories && changed.size() < panel.size() &&
        panel[changed.size()] == L'\\' && equals(changed, panel.substr(0, changed.size())))
        return true;

    // A change below the panel can alter the timestamp displayed for a child.
    const auto separator = changed.find_last_of(L'\\');
    return separator != std::wstring_view::npos && equals(changed.substr(0, separator), panel);
}

// Win32 takes ownership of the allocated memory only after a successful
// SetClipboardData. Do not publish partial UTF-16 strings.
inline bool TryCopyUnicodeNameToClipboard(HWND owner, const std::wstring& name)
{
    if (name.empty())
    {
        OPENSAL_FOCUSED_COPY_TRACE("wide-empty-name", owner, 0, 0);
        return false;
    }
    // Match the bounded acquisition retry of the legacy viewer clipboard
    // path. Clipboard readers can briefly hold the global Win32 lock.
    // Retry only acquisition; never repeat EmptyClipboard/SetClipboardData
    // or re-resolve the selected row while waiting.
    BOOL opened = OpenClipboard(owner);
    DWORD openError = opened ? ERROR_SUCCESS : GetLastError();
    int retries = 0;
    while (!opened && openError == ERROR_ACCESS_DENIED && retries < 20)
    {
        ++retries;
        Sleep(10);
        opened = OpenClipboard(owner);
        openError = opened ? ERROR_SUCCESS : GetLastError();
    }
    if (!opened)
    {
        OPENSAL_FOCUSED_COPY_TRACE("wide-open-failed", owner, openError, static_cast<DWORD>(name.size()));
        SetLastError(openError);
        return false;
    }

    const SIZE_T bytes = (name.size() + 1) * sizeof(wchar_t);
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (memory == nullptr)
    {
#ifdef _DEBUG
        const DWORD traceError = GetLastError();
#endif
        CloseClipboard();
        OPENSAL_FOCUSED_COPY_TRACE("wide-alloc-failed", owner, traceError, static_cast<DWORD>(name.size()));
        return false;
    }

    wchar_t* target = static_cast<wchar_t*>(GlobalLock(memory));
    if (target == nullptr)
    {
#ifdef _DEBUG
        const DWORD traceError = GetLastError();
#endif
        GlobalFree(memory);
        CloseClipboard();
        OPENSAL_FOCUSED_COPY_TRACE("wide-lock-failed", owner, traceError, static_cast<DWORD>(name.size()));
        return false;
    }

    memcpy(target, name.c_str(), bytes);
    GlobalUnlock(memory);
    const bool emptied = EmptyClipboard() != FALSE;
    bool succeeded = emptied && SetClipboardData(CF_UNICODETEXT, memory) != nullptr;
#ifdef _DEBUG
    const DWORD traceError = succeeded ? ERROR_SUCCESS : GetLastError();
#endif
    if (!succeeded)
        GlobalFree(memory);
    CloseClipboard();
#ifdef _DEBUG
    if (retries != 0)
        OPENSAL_FOCUSED_COPY_TRACE("wide-open-recovered", owner, static_cast<DWORD>(retries), static_cast<DWORD>(name.size()));
#endif
    OPENSAL_FOCUSED_COPY_TRACE(emptied ? "wide-set" : "wide-empty-failed", owner, traceError, static_cast<DWORD>(name.size()));
    return succeeded;
}
} // namespace Salamander

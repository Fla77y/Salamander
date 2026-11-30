// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <windows.h>
#include <cstring>
#include <cwchar>
#include <limits>
#include <new>
#include <string>
#include <utility>
#include <vector>

namespace Salamander
{
namespace WorkerDeleteDetail
{
class Handle
{
public:
    HANDLE Value = INVALID_HANDLE_VALUE;
    Handle() = default;
    ~Handle() { Reset(); }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    Handle(Handle&& other) noexcept : Value(other.Value)
    {
        other.Value = INVALID_HANDLE_VALUE;
    }
    void Reset()
    {
        if (Value != INVALID_HANDLE_VALUE)
            CloseHandle(Value);
        Value = INVALID_HANDLE_VALUE;
    }
};

struct FindHandle
{
    HANDLE Value;
    ~FindHandle() { if (Value != INVALID_HANDLE_VALUE) FindClose(Value); }
};

inline bool HasIdentity(const BY_HANDLE_FILE_INFORMATION& value)
{
    return value.nFileIndexHigh != 0 || value.nFileIndexLow != 0;
}

inline bool SameIdentity(const BY_HANDLE_FILE_INFORMATION& first,
                         const BY_HANDLE_FILE_INFORMATION& second)
{
    const DWORD type = FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT;
    return HasIdentity(first) && HasIdentity(second) &&
        first.dwVolumeSerialNumber == second.dwVolumeSerialNumber &&
        first.nFileIndexHigh == second.nFileIndexHigh &&
        first.nFileIndexLow == second.nFileIndexLow &&
        (first.dwFileAttributes & type) == (second.dwFileAttributes & type);
}

inline bool ReadIdentity(HANDLE handle, BY_HANDLE_FILE_INFORMATION& value, DWORD& error)
{
    if (!GetFileInformationByHandle(handle, &value))
    {
        error = GetLastError();
        return false;
    }
    if (!HasIdentity(value))
    {
        error = ERROR_FILE_INVALID;
        return false;
    }
    error = ERROR_SUCCESS;
    return true;
}
} // namespace WorkerDeleteDetail

inline bool ReadDirectoryDeleteIdentity(const std::wstring& extended,
                                        BY_HANDLE_FILE_INFORMATION& identity, DWORD& error)
{
    WorkerDeleteDetail::Handle handle;
    handle.Value = CreateFileW(extended.c_str(), FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
        OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (handle.Value == INVALID_HANDLE_VALUE)
    {
        error = GetLastError();
        return false;
    }
    return WorkerDeleteDetail::ReadIdentity(handle.Value, identity, error);
}

// Owns immutable UTF-16 paths and identities for a permanent-delete script.
// The byte-relocatable COperation array contains only allocated diagnostic
// tokens; no token is ever passed to an A filesystem API.
class WorkerDeletePaths
{
public:
    static constexpr std::size_t NoParent = (std::numeric_limits<std::size_t>::max)();
    struct Entry
    {
        std::wstring Extended;
        std::size_t Parent;
        BY_HANDLE_FILE_INFORMATION Identity;
    };

    const Entry& At(std::size_t index) const { return Entries[index]; }

    static std::string Token(std::size_t index)
    {
        return "UTF16-DEL-\x1f" + std::to_string(index);
    }

    bool Resolve(const char* token, std::size_t& index) const
    {
        const char prefix[] = "UTF16-DEL-\x1f";
        if (token == nullptr || std::strncmp(token, prefix, sizeof(prefix) - 1) != 0)
            return false;
        const char* p = token + sizeof(prefix) - 1;
        if (*p == '\0')
            return false;
        index = 0;
        for (; *p != '\0'; ++p)
        {
            if (*p < '0' || *p > '9')
                return false;
            const auto digit = static_cast<std::size_t>(*p - '0');
            if (index > (NoParent - digit) / 10)
                return false;
            index = index * 10 + digit;
        }
        return index < Entries.size();
    }

    bool GetDisplayPath(const char* token, std::wstring& output) const
    {
        std::size_t index;
        if (!Resolve(token, index))
            return false;
        const std::wstring& path = Entries[index].Extended;
        if (path.compare(0, 8, L"\\\\?\\UNC\\") == 0)
            output = L"\\\\" + path.substr(8);
        else if (path.compare(0, 4, L"\\\\?\\") == 0)
            output = path.substr(4);
        else
            output = path;
        return true;
    }

    // Enumerate without mutations. Directory reparse points are leaf
    // operations, never traversed. Use an explicit stack for deep trees.
    // The returned operation order is children-before-parent.
    bool Build(const std::wstring& root, const BY_HANDLE_FILE_INFORMATION& expected,
               std::vector<std::size_t>& order, bool (*cancel)(), DWORD& error)
    {
        Entries.clear();
        order.clear();
        try
        {
            BY_HANDLE_FILE_INFORMATION identity{};
            if (!ReadDirectoryDeleteIdentity(root, identity, error))
                return false;
            if (!WorkerDeleteDetail::SameIdentity(expected, identity) ||
                (identity.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) !=
                    FILE_ATTRIBUTE_DIRECTORY)
            {
                error = ERROR_FILE_INVALID;
                return false;
            }
            Entries.push_back({root, NoParent, identity});
            std::vector<std::pair<std::size_t, bool>> pending;
            pending.emplace_back(0, false);
            while (!pending.empty())
            {
                if (cancel != nullptr && cancel())
                {
                    error = ERROR_CANCELLED;
                    return false;
                }
                const auto work = pending.back();
                pending.pop_back();
                const std::size_t index = work.first;
                const DWORD attributes = Entries[index].Identity.dwFileAttributes;
                if (work.second ||
                    (attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != FILE_ATTRIBUTE_DIRECTORY)
                {
                    order.push_back(index);
                    continue;
                }

                // Pin ordinary ancestors and current directory while
                // collecting child identities. Do not follow a replaced path.
                std::vector<WorkerDeleteDetail::Handle> parents;
                if (!LockAncestors(index, parents, error))
                    return false;
                WorkerDeleteDetail::Handle directory;
                BY_HANDLE_FILE_INFORMATION current{};
                if (!OpenVerified(index, FILE_READ_ATTRIBUTES, FILE_SHARE_READ,
                                  directory, current, error))
                    return false;
                const std::wstring path = Entries[index].Extended;
                WIN32_FIND_DATAW data{};
                WorkerDeleteDetail::FindHandle find{FindFirstFileW((path + L"\\*").c_str(), &data)};
                if (find.Value == INVALID_HANDLE_VALUE)
                {
                    error = GetLastError();
                    if (error != ERROR_FILE_NOT_FOUND)
                        return false;
                    order.push_back(index);
                    continue;
                }
                pending.emplace_back(index, true);
                for (;;)
                {
                    if (cancel != nullptr && cancel())
                    {
                        error = ERROR_CANCELLED;
                        return false;
                    }
                    if (std::wcscmp(data.cFileName, L".") != 0 &&
                        std::wcscmp(data.cFileName, L"..") != 0)
                    {
                        const std::wstring child = path + L"\\" + data.cFileName;
                        BY_HANDLE_FILE_INFORMATION childIdentity{};
                        if (!ReadDirectoryDeleteIdentity(child, childIdentity, error))
                            return false;
                        const DWORD type = FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT;
                        if ((childIdentity.dwFileAttributes & type) != (data.dwFileAttributes & type))
                        {
                            error = ERROR_FILE_INVALID;
                            return false;
                        }
                        const std::size_t childIndex = Entries.size();
                        Entries.push_back({child, index, childIdentity});
                        pending.emplace_back(childIndex, false);
                    }
                    if (!FindNextFileW(find.Value, &data))
                    {
                        error = GetLastError();
                        if (error != ERROR_NO_MORE_FILES)
                            return false;
                        break;
                    }
                }
            }
            error = ERROR_SUCCESS;
            return true;
        }
        catch (const std::bad_alloc&)
        {
            error = ERROR_NOT_ENOUGH_MEMORY;
            return false;
        }
    }

    // Delete by the verified handle (including links themselves), not by
    // a second name lookup that could address a substituted file.
    bool Delete(const char* token, DWORD& error) const
    {
        try
        {
            std::size_t index;
            if (!Resolve(token, index))
            {
                error = ERROR_INVALID_NAME;
                return false;
            }
            std::vector<WorkerDeleteDetail::Handle> parents;
            if (!LockAncestors(index, parents, error))
                return false;
            WorkerDeleteDetail::Handle handle;
            BY_HANDLE_FILE_INFORMATION actual{};
            if (!OpenVerified(index, DELETE | FILE_READ_ATTRIBUTES,
                              FILE_SHARE_READ | FILE_SHARE_WRITE, handle, actual, error))
                return false;

            FILE_DISPOSITION_INFO disposition{TRUE};
            if ((actual.dwFileAttributes & FILE_ATTRIBUTE_READONLY) == 0)
            {
                if (SetFileInformationByHandle(handle.Value, FileDispositionInfo,
                                               &disposition, sizeof(disposition)))
                {
                    error = ERROR_SUCCESS;
                    return true;
                }
                error = GetLastError();
                return false;
            }

#if defined(FILE_DISPOSITION_FLAG_IGNORE_READONLY_ATTRIBUTE) && defined(FILE_DISPOSITION_FLAG_DELETE)
            // The public FILE_INFO_BY_HANDLE_CLASS ABI assigns 21 to
            // FileDispositionInfoEx. The SDK hides its enumerator before
            // NTDDI_WIN10_RS1 (this project targets Windows 7), even when
            // the flags/structure are declared. Keep the existing minimum
            // Windows target and let the API reject unsupported classes.
            constexpr auto dispositionInfoExClass =
                static_cast<FILE_INFO_BY_HANDLE_CLASS>(21);
#if defined(NTDDI_WIN10_RS1) && (NTDDI_VERSION >= NTDDI_WIN10_RS1)
            static_assert(dispositionInfoExClass == FileDispositionInfoEx,
                          "Unexpected Win32 disposition information class ABI");
#endif
            FILE_DISPOSITION_INFO_EX modern{
                FILE_DISPOSITION_FLAG_DELETE | FILE_DISPOSITION_FLAG_IGNORE_READONLY_ATTRIBUTE};
            if (SetFileInformationByHandle(handle.Value, dispositionInfoExClass,
                                           &modern, sizeof(modern)))
            {
                error = ERROR_SUCCESS;
                return true;
            }
#endif
            // Legacy fallback: clear read-only only on a verified object,
            // restore on failure, and never change another hard link.
            handle.Reset();
            if (!OpenVerified(index, DELETE | FILE_READ_ATTRIBUTES | FILE_WRITE_ATTRIBUTES,
                              FILE_SHARE_READ | FILE_SHARE_WRITE, handle, actual, error))
                return false;
            if ((actual.dwFileAttributes & FILE_ATTRIBUTE_READONLY) != 0)
            {
                if ((actual.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0 &&
                    actual.nNumberOfLinks > 1)
                {
                    error = ERROR_ACCESS_DENIED;
                    return false;
                }
                FILE_BASIC_INFO attributes{};
                attributes.FileAttributes = actual.dwFileAttributes & ~FILE_ATTRIBUTE_READONLY;
                if (attributes.FileAttributes == 0)
                    attributes.FileAttributes = FILE_ATTRIBUTE_NORMAL;
                if (!SetFileInformationByHandle(handle.Value, FileBasicInfo,
                                                &attributes, sizeof(attributes)))
                {
                    error = GetLastError();
                    return false;
                }
            }
            if (SetFileInformationByHandle(handle.Value, FileDispositionInfo,
                                           &disposition, sizeof(disposition)))
            {
                error = ERROR_SUCCESS;
                return true;
            }
            error = GetLastError();
            if ((actual.dwFileAttributes & FILE_ATTRIBUTE_READONLY) != 0)
            {
                FILE_BASIC_INFO restore{};
                restore.FileAttributes = actual.dwFileAttributes;
                if (!SetFileInformationByHandle(handle.Value, FileBasicInfo,
                                                &restore, sizeof(restore)))
                    error = GetLastError();
            }
            return false;
        }
        catch (const std::bad_alloc&)
        {
            error = ERROR_NOT_ENOUGH_MEMORY;
            return false;
        }
    }

private:
    std::vector<Entry> Entries;

    bool OpenVerified(std::size_t index, DWORD access, DWORD share,
                      WorkerDeleteDetail::Handle& handle,
                      BY_HANDLE_FILE_INFORMATION& actual, DWORD& error) const
    {
        const Entry& entry = Entries[index];
        handle.Value = CreateFileW(entry.Extended.c_str(), access, share, nullptr,
            OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        if (handle.Value == INVALID_HANDLE_VALUE)
        {
            error = GetLastError();
            return false;
        }
        if (!WorkerDeleteDetail::ReadIdentity(handle.Value, actual, error))
            return false;
        if (!WorkerDeleteDetail::SameIdentity(entry.Identity, actual))
        {
            error = ERROR_FILE_INVALID;
            return false;
        }
        return true;
    }

    bool LockAncestors(std::size_t index, std::vector<WorkerDeleteDetail::Handle>& handles,
                       DWORD& error) const
    {
        std::vector<std::size_t> chain;
        for (std::size_t p = Entries[index].Parent; p != NoParent; p = Entries[p].Parent)
            chain.push_back(p);
        for (auto p = chain.rbegin(); p != chain.rend(); ++p)
        {
            handles.emplace_back();
            BY_HANDLE_FILE_INFORMATION actual{};
            if (!OpenVerified(*p, FILE_READ_ATTRIBUTES, FILE_SHARE_READ,
                              handles.back(), actual, error))
                return false;
            if ((actual.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) !=
                FILE_ATTRIBUTE_DIRECTORY)
            {
                error = ERROR_FILE_INVALID;
                return false;
            }
        }
        return true;
    }
};
} // namespace Salamander

// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <windows.h>
#include <new>
#include <string>
#include <vector>

namespace Salamander
{
// Retain the ordinary directory chain before resolving a mutation file.
// FILE_LIST_DIRECTORY participates in Win32 sharing checks (attribute-only
// access need not). Share writes because a file rename may internally open
// its destination directory for FILE_WRITE_DATA. Never share DELETE: the
// directory itself must not be renamed or removed while pinned. This is
// not protection against all attribute changes or external drive/share mappings.
class ArchiveMutationParentPins
{
    std::vector<HANDLE> Handles;

    DWORD Pin(const std::wstring& path)
    {
        Handles.push_back(INVALID_HANDLE_VALUE);
        HANDLE& handle = Handles.back();
        handle = CreateFileW(path.c_str(), FILE_LIST_DIRECTORY | FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
            FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        if (handle == INVALID_HANDLE_VALUE)
            return GetLastError();
        BY_HANDLE_FILE_INFORMATION info{};
        if (!GetFileInformationByHandle(handle, &info))
            return GetLastError();
        if (!(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
            (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
            return ERROR_ACCESS_DENIED;
        return ERROR_SUCCESS;
    }

public:
    ArchiveMutationParentPins() = default;
    ArchiveMutationParentPins(const ArchiveMutationParentPins&) = delete;
    ArchiveMutationParentPins& operator=(const ArchiveMutationParentPins&) = delete;
    ~ArchiveMutationParentPins() { Reset(); }

    void Reset() noexcept
    {
        for (auto it = Handles.rbegin(); it != Handles.rend(); ++it)
            if (*it != INVALID_HANDLE_VALUE)
                CloseHandle(*it);
        Handles.clear();
    }

    bool StillOrdinary() const noexcept
    {
        if (Handles.empty())
            return false;
        for (HANDLE handle : Handles)
        {
            BY_HANDLE_FILE_INFORMATION info{};
            if (!GetFileInformationByHandle(handle, &info) ||
                !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
                (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
                return false;
        }
        return true;
    }

    // extended is the validated absolute path produced by
    // TryMakeExtendedLengthPath, including a nonempty file leaf.
    DWORD Open(const std::wstring& extended) noexcept
    {
        if (!Handles.empty())
            return ERROR_INVALID_PARAMETER;
        try
        {
            std::size_t rootEnd = 0;
            if (extended.compare(0, 8, L"\\\\?\\UNC\\") == 0)
            {
                const auto serverEnd = extended.find(L'\\', 8);
                if (serverEnd == std::wstring::npos)
                    return ERROR_INVALID_NAME;
                const auto shareEnd = extended.find(L'\\', serverEnd + 1);
                if (shareEnd == std::wstring::npos)
                    return ERROR_INVALID_NAME;
                rootEnd = shareEnd + 1;
            }
            else if (extended.size() >= 7 && extended.compare(0, 4, L"\\\\?\\") == 0 &&
                     extended[5] == L':' && extended[6] == L'\\')
                rootEnd = 7;
            else
                return ERROR_INVALID_NAME;

            if (extended.size() <= rootEnd || extended.back() == L'\\')
                return ERROR_INVALID_NAME;
            const auto last = extended.find_last_of(L'\\');
            DWORD error = Pin(extended.substr(0, rootEnd));
            for (std::size_t start = rootEnd; error == ERROR_SUCCESS && start <= last;)
            {
                const auto end = extended.find(L'\\', start);
                error = Pin(extended.substr(0, end));
                start = end + 1;
            }
            if (error != ERROR_SUCCESS)
                Reset();
            return error;
        }
        catch (const std::bad_alloc&)
        {
            Reset();
            return ERROR_NOT_ENOUGH_MEMORY;
        }
        catch (...)
        {
            Reset();
            return ERROR_INVALID_DATA;
        }
    }
};
} // namespace Salamander

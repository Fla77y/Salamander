// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <windows.h>
#include <new>
#include <string>

namespace Salamander::PackSpawnDetail
{
// Convert the legacy macro result exactly as ACP text, rejecting malformed
// byte sequences rather than silently substituting characters.
inline DWORD PackAnsiToWide(const char* text, std::wstring& wide)
{
    wide.clear();
    if (!text)
        return ERROR_SUCCESS;
    const int count = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS,
                                          text, -1, nullptr, 0);
    if (!count)
        return GetLastError();
    wide.resize(static_cast<std::size_t>(count));
    if (MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS,
                            text, -1, wide.data(), count) != count)
        return GetLastError();
    wide.resize(static_cast<std::size_t>(count - 1));
    return ERROR_SUCCESS;
}

// Build the absolute helper path from the actual executable location. The
// module path comes from GetModuleFileNameW; no ACP round trip is involved.
inline DWORD BuildPackSpawnPath(std::wstring& path, const char* helperName)
{
    const auto separator = path.find_last_of(L'\\');
    if (separator == std::wstring::npos)
        return ERROR_BAD_PATHNAME;
    path.resize(separator + 1);
    path.append(L"utils\\");
    std::wstring helper;
    const DWORD converted = PackAnsiToWide(helperName, helper);
    if (converted != ERROR_SUCCESS)
        return converted;
    path.append(helper);
    if (path.size() >= MAX_PATH && path.compare(0, 4, L"\\\\?\\") != 0 &&
        path.compare(0, 4, L"\\\\.\\") != 0)
    {
        if (path.compare(0, 2, L"\\\\") == 0)
            path = L"\\\\?\\UNC\\" + path.substr(2);
        else if (path.size() >= 3 && path[1] == L':' && path[2] == L'\\')
            path.insert(0, L"\\\\?\\");
        else
            return ERROR_BAD_PATHNAME;
    }
    if (path.size() >= 32767)
        return ERROR_FILENAME_EXCED_RANGE;

    return ERROR_SUCCESS;
}

inline DWORD PreparePackSpawnCommand(const std::wstring& helperPath, const char* helperParameters,
                              const char* command, const char* currentDir,
                              std::wstring& application, std::wstring& fullCommand,
                              std::wstring& directory) noexcept
{
    try
    {
        if (!command || !*command || helperPath.empty())
            return ERROR_INVALID_PARAMETER;
        std::wstring child, parameters;
        DWORD error = PackAnsiToWide(command, child);
        if (error != ERROR_SUCCESS)
            return error;
        error = PackAnsiToWide(currentDir, directory);
        if (error != ERROR_SUCCESS)
            return error;
        error = PackAnsiToWide(helperParameters, parameters);
        if (error != ERROR_SUCCESS)
            return error;
        application = helperPath;
        fullCommand = L"\"" + application + L"\" " + parameters + L" " + child;
        // CreateProcessW's maximum includes the terminating NUL.
        return fullCommand.size() < 32767 ? ERROR_SUCCESS : ERROR_FILENAME_EXCED_RANGE;
    }
    catch (const std::bad_alloc&)
    {
        return ERROR_NOT_ENOUGH_MEMORY;
    }
    catch (...)
    {
        return ERROR_INVALID_DATA;
    }
}

inline bool PackSpawnFitsDosLimit(const std::wstring& fullCommand) noexcept
{
    char bytes[128]{};
    const int count = WideCharToMultiByte(CP_ACP, 0, fullCommand.c_str(), -1,
        bytes, static_cast<int>(sizeof(bytes)), nullptr, nullptr);
    if (!count)
        return false;
    wchar_t roundTrip[128]{};
    const int chars = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS,
        bytes, count, roundTrip, static_cast<int>(sizeof(roundTrip) / sizeof(roundTrip[0])));
    return chars > 0 && fullCommand == roundTrip;
}

inline bool ExtractPackProgramName(const char* command, std::string& program) noexcept
{
    program.clear();
    if (!command)
        return false;
    try
    {
        const char* begin = command;
        while (*begin == ' ' || *begin == '\t')
            ++begin;
        const bool quoted = *begin == '"';
        if (quoted)
            ++begin;
        const char* end = begin;
        while (*end && *end != '"' && (quoted || (*end != ' ' && *end != '\t')))
            ++end;
        program.assign(begin, end);
        return true;
    }
    catch (...)
    {
        return false;
    }
}

} // namespace Salamander::PackSpawnDetail

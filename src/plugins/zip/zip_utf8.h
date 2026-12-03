// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <windows.h>
#include <cstring>
#include <cwchar>
#include <string>
#include <string_view>

namespace ZipName
{
inline int Utf8NameLength(const char* bytes, int length)
{
    if (bytes == nullptr || length <= 0 ||
        std::memchr(bytes, 0, static_cast<std::size_t>(length)) != nullptr)
        return 0;
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes, length, nullptr, 0);
}

inline bool DecodeExplicitUtf8(const char* bytes, int length, std::wstring& name)
{
    name.clear();
    const int units = Utf8NameLength(bytes, length);
    if (units == 0)
        return false;
    std::wstring decoded(static_cast<std::size_t>(units), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes, length, decoded.data(), units) != units)
        return false;
    name.swap(decoded);
    return true;
}

// Build the ZIP panel path in UTF-16 before an optional legacy projection.
// Keep the original ZIP bytes and exact decoded name available to callers of DecodeExplicitUtf8.
inline bool DecodeExplicitUtf8Path(const char* bytes, int length, std::wstring& path, bool& directory)
{
    path.clear();
    directory = false;
    std::wstring name;
    if (!DecodeExplicitUtf8(bytes, length, name))
        return false;

    constexpr WCHAR separators[] = L"/\\";
    path.reserve(name.size());
    std::size_t start = name.find_first_not_of(separators);
    while (start != std::wstring::npos)
    {
        if (!path.empty())
            path.push_back(L'\\');

        const std::size_t end = name.find_first_of(separators, start);
        const std::wstring_view component = std::wstring_view(name).substr(start, end - start);
        const std::size_t first = component.find_first_not_of(L' ');
        const std::size_t last = component.find_last_not_of(L' ');
        for (std::size_t index = 0; index < component.size(); ++index)
        {
            const WCHAR value = component[index];
            const bool edgeSpace = value == L' ' && (index < first || index > last);
            const bool illegal = value < 32 || std::wcschr(L"*?<>|\":", value) != nullptr;
            path.push_back(edgeSpace || illegal ? L'_' : value);
        }

        if (end == std::wstring::npos)
            break;
        start = name.find_first_not_of(separators, end);
        directory = start == std::wstring::npos;
    }
    return !path.empty();
}

inline bool ToLegacyNameExact(const std::wstring& name, std::string& encoded)
{
    if (name.empty() || name.size() > 0xFFFF)
        return false;
    const int units = static_cast<int>(name.size());
    const int bytes = WideCharToMultiByte(CP_ACP, 0, name.data(), units, nullptr, 0, nullptr, nullptr);
    if (bytes <= 0)
        return false;
    std::string candidate(static_cast<std::size_t>(bytes), '\0');
    if (WideCharToMultiByte(CP_ACP, 0, name.data(), units, candidate.data(), bytes, nullptr, nullptr) != bytes)
        return false;
    std::wstring roundTrip(name.size(), L'\0');
    if (MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, candidate.data(), bytes, roundTrip.data(), units) != units ||
        roundTrip != name)
        return false;
    encoded.swap(candidate);
    return true;
}
} // namespace ZipName

// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <windows.h>
#include <cstring>
#include <cwchar>
#include <optional>
#include <string>
#include <string_view>

namespace ZipName
{
// APPNOTE 4.6.9: version 1 of the Unicode Path extra has the CRC-32 of
// the raw filename and then its UTF-8 spelling. Return a borrowed byte view.
// An engaged empty view means the explicitly declared name is unusable.
template <class Crc32>
std::optional<std::string_view> FindExplicitUtf8Name(std::string_view rawName, bool markedUtf8,
                                                     std::string_view extraFields, Crc32 checksum)
{
    if (markedUtf8)
        return rawName;

    constexpr unsigned unicodePathTag = 0x7075;
    constexpr std::size_t extraHeaderSize = 4;
    constexpr std::size_t pathHeaderSize = 1 + sizeof(DWORD);
    std::optional<DWORD> rawCrc;
    std::optional<std::string_view> utf8Name;
    while (extraFields.size() >= extraHeaderSize)
    {
        const auto* header = reinterpret_cast<const unsigned char*>(extraFields.data());
        const unsigned tag = header[0] | (header[1] << 8);
        const std::size_t length = header[2] | (header[3] << 8);
        extraFields.remove_prefix(extraHeaderSize);
        if (length > extraFields.size())
            break;

        const auto data = extraFields.substr(0, length);
        if (tag == unicodePathTag && data.size() >= pathHeaderSize && data[0] == 1)
        {
            const auto* crc = reinterpret_cast<const unsigned char*>(data.data() + 1);
            const DWORD fieldCrc = static_cast<DWORD>(crc[0]) |
                                   (static_cast<DWORD>(crc[1]) << 8) |
                                   (static_cast<DWORD>(crc[2]) << 16) |
                                   (static_cast<DWORD>(crc[3]) << 24);
            if (!rawCrc)
                rawCrc = checksum(rawName);
            if (*rawCrc == fieldCrc)
            {
                const auto name = data.substr(pathHeaderSize);
                if (utf8Name && *utf8Name != name)
                    return std::string_view{}; // Conflicting spellings for the same raw name.
                utf8Name = name;
            }
        }
        extraFields.remove_prefix(length);
    }
    return utf8Name;
}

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

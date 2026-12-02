// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <windows.h>
#include <cstring>
#include <string>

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

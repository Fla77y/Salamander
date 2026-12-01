// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <cstddef>
#include <cstring>

namespace Salamander
{
// Transitional ASCII-only archive panel support. This is the existing
// combined archive/panel/history buffer contract, not the Windows W limit.
// Reserve the separator, a possible trailing separator and the terminator.
inline std::size_t ExtendedAsciiArchiveMemberLimit(std::size_t archiveLength)
{
    constexpr std::size_t capacity = 2 * MAX_PATH;
    return archiveLength < MAX_PATH && archiveLength + 3 < capacity
        ? capacity - archiveLength - 3 : 0;
}

inline bool IsExtendedAsciiArchiveComponent(const char* name, std::size_t length)
{
    if (!name || !length || length > MAX_PATH - 5 ||
        name[length - 1] == '.' || name[length - 1] == ' ')
        return false;
    for (std::size_t i = 0; i < length; ++i)
    {
        const unsigned char c = static_cast<unsigned char>(name[i]);
        if (c < 0x20 || c > 0x7e || c == '\\' || c == '/' || c == ':' ||
            c == '<' || c == '>' || c == '"' || c == '|' || c == '?' || c == '*')
            return false;
    }
    return true;
}

inline bool IsExtendedAsciiArchivePath(const char* path, std::size_t limit)
{
    if (!path || !limit)
        return false;
    if (*path == '\\')
        ++path;
    if (std::strlen(path) > limit)
        return false;
    while (*path)
    {
        const char* end = std::strchr(path, '\\');
        if (!end)
            return IsExtendedAsciiArchiveComponent(path, std::strlen(path));
        if (!IsExtendedAsciiArchiveComponent(path, static_cast<std::size_t>(end - path)) ||
            !end[1])
            return false;
        path = end + 1;
    }
    return true; // root
}

inline bool IsExtendedAsciiArchiveMember(const char* parent, const char* name,
                                         std::size_t nameLength, std::size_t limit)
{
    if (!name || std::strlen(name) != nameLength ||
        !IsExtendedAsciiArchiveComponent(name, nameLength) || nameLength > limit)
        return false;
    if (!parent || !*parent)
        return true;
    if (!IsExtendedAsciiArchivePath(parent, limit))
        return false;
    if (*parent == '\\')
        ++parent;
    const auto length = std::strlen(parent);
    return !length || (length < limit && nameLength <= limit - length - 1);
}
} // namespace Salamander

// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <cstdint>
#include <string_view>

namespace ZipWide
{
// Offsets are physical positions in the same open archive, after any prefix
// adjustment. The central directory is the exclusive upper bound for data.
struct MemberLayout
{
    std::uint16_t Flags;
    std::uint16_t Method;
    std::uint32_t Crc;
    std::uint64_t Packed;
    std::uint64_t Unpacked;
    std::string_view RawName;
};

enum class LayoutResult { Valid, Invalid, Unsupported };

inline LayoutResult ValidateLocalMember(const MemberLayout& central, const MemberLayout& local,
                                        std::uint64_t prefix, std::uint64_t headerOffset,
                                        std::uint16_t localExtraLength, std::uint64_t centralOffset,
                                        std::uint64_t& dataOffset)
{
    constexpr std::uint64_t fixedLocalSize = 30;
    if (central.RawName.empty() || central.RawName.size() > 0xffffu ||
        central.RawName.find('\0') != std::string_view::npos ||
        central.RawName != local.RawName || central.Flags != local.Flags ||
        central.Method != local.Method || headerOffset < prefix || headerOffset > centralOffset)
        return LayoutResult::Invalid;

    // First extraction stage: unencrypted Store/Deflate, no data descriptor
    // or ZIP64 local sizes. Fail closed rather than interpreting other layouts
    // as ordinary payload. These limits are not applied to listing or legacy IO.
    if ((central.Method != 0 && central.Method != 8) ||
        (central.Flags & ~(central.Method == 8 ? 0x0806u : 0x0800u)) != 0 ||
        local.Packed == 0xffffffffu || local.Unpacked == 0xffffffffu)
        return LayoutResult::Unsupported;
    if (central.Crc != local.Crc || central.Packed != local.Packed ||
        central.Unpacked != local.Unpacked ||
        (central.Method == 0 && central.Packed != central.Unpacked))
        return LayoutResult::Invalid;

    const std::uint64_t headerSize = fixedLocalSize + local.RawName.size() + localExtraLength;
    const std::uint64_t available = centralOffset - headerOffset;
    if (headerSize > available || central.Packed > available - headerSize)
        return LayoutResult::Invalid;
    dataOffset = headerOffset + headerSize;
    return LayoutResult::Valid;
}
} // namespace ZipWide

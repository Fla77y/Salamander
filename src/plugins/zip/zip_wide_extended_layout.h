// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "zip_wide_preflight.h"
#include "zip_wide_zipcrypto.h"

namespace ZipWide
{
struct ExtendedLayout
{
    std::uint64_t DataOffset;
    std::uint64_t PayloadEnd;
    bool Descriptor;
    bool Descriptor64;
};

// Called only for a bounded field of at most eight little-endian bytes.
inline std::uint64_t ReadLayoutLE(std::string_view bytes)
{
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < bytes.size(); ++i)
        value |= static_cast<std::uint64_t>(static_cast<unsigned char>(bytes[i])) << (8 * i);
    return value;
}

// WinZip AES extra field: version, vendor "AE", strength and actual method.
struct AesMember
{
    unsigned Version = 0;
    unsigned Strength = 0;
    unsigned Method = 0;
    std::uint64_t Overhead() const { return 4u * Strength + 16u; }
};

inline LayoutResult ParseAesMember(std::string_view extra, AesMember& output)
{
    AesMember candidate{};
    bool found = false;
    while (!extra.empty())
    {
        if (extra.size() < 4)
            return LayoutResult::Invalid;
        const auto tag = ReadLayoutLE(extra.substr(0, 2));
        const auto length = static_cast<std::size_t>(ReadLayoutLE(extra.substr(2, 2)));
        extra.remove_prefix(4);
        if (length > extra.size())
            return LayoutResult::Invalid;
        if (tag == 0x9901u)
        {
            if (found || length != 7)
                return LayoutResult::Invalid;
            found = true;
            candidate.Version = static_cast<unsigned>(ReadLayoutLE(extra.substr(0, 2)));
            candidate.Strength = static_cast<unsigned>(ReadLayoutLE(extra.substr(4, 1)));
            candidate.Method = static_cast<unsigned>(ReadLayoutLE(extra.substr(5, 2)));
            if (extra.substr(2, 2) != "AE" || candidate.Strength < 1 || candidate.Strength > 3)
                return LayoutResult::Invalid;
            if ((candidate.Version != 1 && candidate.Version != 2) ||
                (candidate.Method != 0 && candidate.Method != 8))
                return LayoutResult::Unsupported;
        }
        extra.remove_prefix(length);
    }
    if (!found)
        return LayoutResult::Invalid;
    output = candidate;
    return LayoutResult::Valid;
}

inline LayoutResult ResolveExtendedLayout(const MemberLayout& central, const MemberLayout& local,
                                           std::string_view extra, bool centralZip64Sizes,
                                           std::uint64_t prefix, std::uint64_t headerOffset,
                                           std::uint64_t centralOffset, ExtendedLayout& output,
                                           bool allowTraditionalEncryption = false, std::uint64_t aesOverhead = 0)
{
    constexpr std::uint64_t marker = 0xffffffffu;
    const bool descriptor = (central.Flags & 8u) != 0;
    const bool encrypted = (central.Flags & 1u) != 0;
    const bool localMarker = local.Packed == marker || local.Unpacked == marker;
    if (extra.size() > 0xffffu)
        return LayoutResult::Invalid;
    if (!descriptor && !localMarker && !encrypted)
    {
        std::uint64_t offset = 0;
        const auto result = ValidateLocalMember(central, local, prefix, headerOffset,
            static_cast<std::uint16_t>(extra.size()), centralOffset, offset);
        if (result == LayoutResult::Valid)
            output = {offset, offset + central.Packed, false, false};
        return result;
    }

    if (central.RawName.empty() || central.RawName.size() > 0xffffu ||
        central.RawName.find('\0') != std::string_view::npos || central.RawName != local.RawName ||
        central.Flags != local.Flags || central.Method != local.Method ||
        headerOffset < prefix || headerOffset > centralOffset)
        return LayoutResult::Invalid;
    const unsigned allowed = (central.Method == 8 ? 0x080eu : 0x0808u) |
                             (allowTraditionalEncryption ? 1u : 0u);
    if ((central.Method != 0 && central.Method != 8) || (central.Flags & ~allowed) != 0)
        return LayoutResult::Unsupported;
    const std::uint64_t overhead = encrypted ? (aesOverhead ? aesOverhead : ZipCrypto::HeaderSize) : 0;
    if (central.Packed < overhead ||
        (central.Method == 0 && central.Packed - overhead != central.Unpacked))
        return LayoutResult::Invalid;

    const std::uint64_t headerSize = 30 + local.RawName.size() + extra.size();
    const std::uint64_t available = centralOffset - headerOffset;
    if (headerSize > available || central.Packed > available - headerSize)
        return LayoutResult::Invalid;

    const auto matches = [descriptor](std::uint64_t value, std::uint64_t expected) {
        return value == expected || (descriptor && value == 0);
    };
    bool zip64Extra = false;
    while (!extra.empty())
    {
        if (extra.size() < 4)
            return LayoutResult::Invalid;
        const auto tag = ReadLayoutLE(extra.substr(0, 2));
        const auto size = static_cast<std::size_t>(ReadLayoutLE(extra.substr(2, 2)));
        extra.remove_prefix(4);
        if (size > extra.size())
            return LayoutResult::Invalid;
        if (tag == 1)
        {
            // Local ZIP64 extra contains both sizes, in unpacked/packed order.
            if (zip64Extra || size != 16 ||
                !matches(ReadLayoutLE(extra.substr(0, 8)), central.Unpacked) ||
                !matches(ReadLayoutLE(extra.substr(8, 8)), central.Packed))
                return LayoutResult::Invalid;
            zip64Extra = true;
        }
        extra.remove_prefix(size);
    }
    if ((localMarker && !zip64Extra) ||
        (local.Packed != marker && !matches(local.Packed, central.Packed)) ||
        (local.Unpacked != marker && !matches(local.Unpacked, central.Unpacked)) ||
        !matches(local.Crc, central.Crc))
        return LayoutResult::Invalid;

    const auto offset = headerOffset + headerSize;
    const bool wide = centralZip64Sizes || localMarker || zip64Extra ||
                      central.Packed >= marker || central.Unpacked >= marker;
    output = {offset, offset + central.Packed, descriptor, descriptor && wide};
    return LayoutResult::Valid;
}

// The caller reads at most 24 bytes starting exactly at PayloadEnd, never
// crossing the central directory. Do not search for signatures in payloads.
// A CRC may itself equal the optional signature, so accept only one match.
inline bool ValidateDescriptor(const MemberLayout& central, bool wide, std::string_view bytes,
                               std::uint32_t& consumed)
{
    const std::size_t width = wide ? 8 : 4;
    const std::size_t body = 4 + 2 * width;
    const auto matches = [&](std::size_t start) {
        return bytes.size() >= start + body &&
               ReadLayoutLE(bytes.substr(start, 4)) == central.Crc &&
               ReadLayoutLE(bytes.substr(start + 4, width)) == central.Packed &&
               ReadLayoutLE(bytes.substr(start + 4 + width, width)) == central.Unpacked;
    };
    const bool unsignedMatch = matches(0);
    const bool signedMatch = bytes.size() >= 4 && ReadLayoutLE(bytes.substr(0, 4)) == 0x08074b50u && matches(4);
    if (unsignedMatch == signedMatch)
        return false;
    consumed = static_cast<std::uint32_t>(body + (signedMatch ? 4 : 0));
    return true;
}
} // namespace ZipWide

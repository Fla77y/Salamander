// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/plugins/zip/zip_wide_extended_layout.h"
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace ZipWide;

static void Require(bool condition, const char* message)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

static void Append(std::string& bytes, std::uint64_t value, unsigned width)
{
    for (unsigned i = 0; i < width; ++i)
        bytes.push_back(static_cast<char>((value >> (8 * i)) & 255u));
}

static std::string Extra(std::uint64_t unpacked, std::uint64_t packed)
{
    std::string bytes;
    Append(bytes, 1, 2); Append(bytes, 16, 2);
    Append(bytes, unpacked, 8); Append(bytes, packed, 8);
    return bytes;
}

static std::string Descriptor(const MemberLayout& member, bool wide, bool signature)
{
    std::string bytes;
    if (signature) Append(bytes, 0x08074b50u, 4);
    Append(bytes, member.Crc, 4);
    Append(bytes, member.Packed, wide ? 8 : 4);
    Append(bytes, member.Unpacked, wide ? 8 : 4);
    return bytes;
}

int main()
{
    const MemberLayout central{0x0808, 8, 0x12345678, 4, 9, "name"};
    const MemberLayout local{central.Flags, central.Method, 0, 0, 0, central.RawName};
    ExtendedLayout result{};
    Require(ResolveExtendedLayout(central, local, {}, false, 10, 10, 100, result) == LayoutResult::Valid &&
            result.DataOffset == 44 && result.PayloadEnd == 48 && result.Descriptor && !result.Descriptor64, "32-bit descriptor layout");
    for (const bool signature : {false, true})
    {
        const auto bytes = Descriptor(central, false, signature);
        std::uint32_t consumed = 99;
        Require(ValidateDescriptor(central, false, bytes, consumed) && consumed == bytes.size(), "32-bit descriptor exact match");
        consumed = 99;
        Require(!ValidateDescriptor(central, false, std::string_view(bytes).substr(0, bytes.size() - 1), consumed) && consumed == 99, "truncated descriptor");
    }
    auto wideCentral = central;
    wideCentral.Packed = 0x100000004ull;
    wideCentral.Unpacked = 0x100000009ull;
    auto wideLocal = local;
    wideLocal.Packed = wideLocal.Unpacked = 0xffffffffu;
    const auto zeroExtra = Extra(0, 0);
    const auto end = 0x200000000ull;
    Require(ResolveExtendedLayout(wideCentral, wideLocal, zeroExtra, true, 10, 10, end, result) == LayoutResult::Valid &&
            result.Descriptor64 && result.PayloadEnd == 64 + wideCentral.Packed, "ZIP64 descriptor placeholders and 64-bit bounds");
    for (const bool signature : {false, true})
    {
        auto bytes = Descriptor(wideCentral, true, signature);
        std::uint32_t consumed = 99;
        Require(ValidateDescriptor(wideCentral, true, bytes, consumed) && consumed == bytes.size(), "64-bit descriptor exact match");
        bytes.back() ^= 1;
        consumed = 99;
        Require(!ValidateDescriptor(wideCentral, true, bytes, consumed) && consumed == 99, "64-bit descriptor size mismatch");
    }
    auto noDesc = wideCentral; noDesc.Flags = static_cast<std::uint16_t>(noDesc.Flags & ~8u);
    auto noDescLocal = wideLocal; noDescLocal.Flags = noDesc.Flags; noDescLocal.Crc = noDesc.Crc;
    Require(ResolveExtendedLayout(noDesc, noDescLocal, Extra(noDesc.Unpacked, noDesc.Packed), true, 10, 10, end, result) == LayoutResult::Valid &&
            !result.Descriptor && result.PayloadEnd == 64 + noDesc.Packed, "ZIP64 local exact sizes without descriptor");
    Require(ResolveExtendedLayout(noDesc, noDescLocal, zeroExtra, true, 10, 10, end, result) == LayoutResult::Invalid, "ZIP64 placeholders forbidden without descriptor");
    Require(ResolveExtendedLayout(wideCentral, wideLocal, {}, true, 10, 10, end, result) == LayoutResult::Invalid, "missing ZIP64 extra");
    Require(ResolveExtendedLayout(wideCentral, wideLocal, zeroExtra + zeroExtra, true, 10, 10, end, result) == LayoutResult::Invalid, "duplicate ZIP64 extra");
    Require(ResolveExtendedLayout(wideCentral, wideLocal, std::string_view(zeroExtra).substr(0, 19), true, 10, 10, end, result) == LayoutResult::Invalid, "truncated ZIP64 extra");
    Require(ResolveExtendedLayout(wideCentral, wideLocal, Extra(1, 0), true, 10, 10, end, result) == LayoutResult::Invalid, "contradictory ZIP64 size");
    Require(ResolveExtendedLayout(wideCentral, wideLocal, zeroExtra, true, 10, 10, 100, result) == LayoutResult::Invalid, "payload crosses central directory");
    auto conflict = local; conflict.Crc = 1;
    Require(ResolveExtendedLayout(central, conflict, {}, false, 10, 10, 100, result) == LayoutResult::Invalid, "contradictory local CRC");
    auto signatureCrc = central; signatureCrc.Crc = 0x08074b50u;
    std::uint32_t consumed = 0;
    Require(ValidateDescriptor(signatureCrc, false, Descriptor(signatureCrc, false, false), consumed) && consumed == 12, "CRC equal to signature is not misclassified");
    auto ambiguous = signatureCrc; ambiguous.Packed = ambiguous.Unpacked = 0x08074b50u;
    consumed = 99;
    Require(!ValidateDescriptor(ambiguous, false, Descriptor(ambiguous, false, true), consumed) && consumed == 99, "ambiguous signed and unsigned descriptor rejected");
    std::puts("PASS: ZIP wide ZIP64 local sizes, signed/unsigned descriptors, malformed layouts and 64-bit bounds.");
}

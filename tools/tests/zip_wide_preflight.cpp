// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/plugins/zip/zip_wide_preflight.h"
#include <cstdio>
#include <cstdlib>
#include <limits>

using ZipWide::LayoutResult;
using ZipWide::MemberLayout;

static void Require(bool result, const char* message)
{
    if (!result)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

int main()
{
    const MemberLayout original{0x0800, 0, 0x12345678, 4, 4, "\xe6\x9d\xb1\xe4\xba\xac.txt"};
    const std::uint64_t header = 64;
    const std::uint64_t payload = header + 30 + original.RawName.size() + 2;
    std::uint64_t offset = 0;
    Require(ZipWide::ValidateLocalMember(original, original, 64, header, 2, payload + 4, offset) == LayoutResult::Valid && offset == payload,
            "exact prefixed stored member and exclusive end boundary");
    auto verify = [&](MemberLayout central, MemberLayout local, LayoutResult expected, const char* message) {
        offset = 777;
        Require(ZipWide::ValidateLocalMember(central, local, 64, header, 2, payload + 4, offset) == expected && offset == 777, message);
    };
    auto changed = original;
    changed.RawName = "other.txt";
    verify(original, changed, LayoutResult::Invalid, "different raw name");
    changed = original; ++changed.Crc;
    verify(original, changed, LayoutResult::Invalid, "different CRC");
    changed = original; ++changed.Packed;
    verify(original, changed, LayoutResult::Invalid, "different size");
    changed = original; changed.Method = 8;
    verify(original, changed, LayoutResult::Invalid, "different method");
    changed = original; changed.Flags |= 1;
    verify(changed, changed, LayoutResult::Unsupported, "encrypted member");
    changed = original; changed.Flags |= 8;
    verify(changed, changed, LayoutResult::Unsupported, "descriptor layout");
    changed = original; changed.Method = 9;
    verify(changed, changed, LayoutResult::Unsupported, "other compression method");
    changed = original; changed.Packed = 0xffffffffu;
    verify(changed, changed, LayoutResult::Unsupported, "ZIP64 local sentinel");
    changed = original; changed.Unpacked = 5;
    verify(changed, changed, LayoutResult::Invalid, "inconsistent stored sizes");
    changed = original; changed.RawName = std::string_view("a\0b", 3);
    verify(changed, changed, LayoutResult::Invalid, "embedded NUL");
    offset = 777;
    Require(ZipWide::ValidateLocalMember(original, original, 64, header, 2, payload + 3, offset) == LayoutResult::Invalid && offset == 777,
            "payload overlaps central directory");
    Require(ZipWide::ValidateLocalMember(original, original, 65, header, 2, payload + 4, offset) == LayoutResult::Invalid && offset == 777,
            "local header within unrelated prefix");
    const auto maximum = (std::numeric_limits<std::uint64_t>::max)();
    Require(ZipWide::ValidateLocalMember(original, original, 0, maximum - 2, 2, maximum, offset) == LayoutResult::Invalid && offset == 777,
            "offset addition cannot wrap");
    changed = original; changed.Method = 8; changed.Flags |= 2; changed.Unpacked = 100;
    Require(ZipWide::ValidateLocalMember(changed, changed, 64, header, 2, payload + 4, offset) == LayoutResult::Valid && offset == payload,
            "ordinary deflate compressed size bounds");
    changed = original; changed.Packed = changed.Unpacked = 0;
    Require(ZipWide::ValidateLocalMember(changed, changed, 64, header, 2, payload, offset) == LayoutResult::Valid && offset == payload,
            "empty stored member");
    std::puts("PASS: ZIP wide extraction local identity, supported layout and overflow-safe bounds.");
}

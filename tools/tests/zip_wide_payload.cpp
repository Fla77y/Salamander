// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/plugins/zip/zip_wide_payload.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#ifdef ZIP_WIDE_TEST_SYSTEM_ZLIB
#include <zlib.h>
#endif

using namespace ZipWide;

static void Require(bool condition, const char* message)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

// Independent, bitwise CRC reference (known standard check vector below).
static std::uint32_t Crc(const unsigned char* data, std::uint32_t size, std::uint32_t crc)
{
    crc ^= 0xffffffffu;
    while (size-- != 0)
    {
        crc ^= *data++;
        for (unsigned bit = 0; bit != 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1u) ? 0xedb88320u : 0u);
    }
    return crc ^ 0xffffffffu;
}

struct Fixture
{
    std::string Source;
    std::string Destination;
    std::size_t Position = 0;
    bool FailRead = false;
    bool FailWrite = false;
    unsigned Checks = 0;
    unsigned CancelAt = 0;

    explicit Fixture(std::string source) : Source(std::move(source)) {}

    template<class Decoder>
    PayloadResult Run(unsigned method, std::uint64_t packed, std::uint64_t unpacked,
                      std::uint32_t crc, Decoder decode)
    {
        return TransferPayload(method, packed, unpacked, crc,
            [&](unsigned char* data, std::uint32_t size) {
                if (FailRead || size > Source.size() - Position)
                    return false;
                std::copy_n(Source.data() + Position, size, data);
                Position += size;
                return true;
            },
            [&](const unsigned char* data, std::uint32_t size) {
                if (FailWrite)
                    return false;
                Destination.append(reinterpret_cast<const char*>(data), size);
                return true;
            },
            [&]() { return ++Checks != CancelAt; }, Crc, decode);
    }
};

int main()
{
    constexpr std::uint32_t checkCrc = 0xcbf43926u;
    const std::string check = "123456789";
    auto forbidden = [](unsigned char*, std::uint32_t, unsigned char*, std::uint32_t) {
        Require(false, "stored data must not invoke inflater");
        return InflateStep{InflateResult::Invalid, 0, 0};
    };
    Require(Crc(reinterpret_cast<const unsigned char*>(check.data()), 9, 0) == checkCrc, "CRC reference check vector");
    Fixture stored(check);
    Require(stored.Run(0, 9, 9, checkCrc, forbidden) == PayloadResult::Success && stored.Destination == check, "stored byte identity");
    Fixture empty("");
    Require(empty.Run(0, 0, 0, 0, forbidden) == PayloadResult::Success && empty.Destination.empty(), "empty member");
    Fixture large(std::string(100000, 'x'));
    const auto largeCrc = Crc(reinterpret_cast<const unsigned char*>(large.Source.data()), 100000, 0);
    Require(large.Run(0, 100000, 100000, largeCrc, forbidden) == PayloadResult::Success && large.Source == large.Destination, "multi-chunk stored data");
    Fixture wrongCrc(check);
    Require(wrongCrc.Run(0, 9, 9, 0, forbidden) == PayloadResult::CrcMismatch, "CRC mismatch");
    Fixture wrongSize(check);
    Require(wrongSize.Run(0, 9, 8, checkCrc, forbidden) == PayloadResult::Invalid && wrongSize.Position == 0, "stored size mismatch before read");
    Fixture shortRead(check);
    Require(shortRead.Run(0, 10, 10, checkCrc, forbidden) == PayloadResult::ReadFailed && shortRead.Destination.empty(), "short input");
    Fixture failedOutput(check); failedOutput.FailWrite = true;
    Require(failedOutput.Run(0, 9, 9, checkCrc, forbidden) == PayloadResult::OutputFailed, "sink rejection");
    Fixture cancelled(check); cancelled.CancelAt = 1;
    Require(cancelled.Run(0, 9, 9, checkCrc, forbidden) == PayloadResult::Cancelled && cancelled.Position == 0, "cancel before input");
    Fixture finalCancel(check); finalCancel.CancelAt = 2;
    Require(finalCancel.Run(0, 9, 9, checkCrc, forbidden) == PayloadResult::Cancelled, "cancel before completion");
    Fixture unknown(check);
    Require(unknown.Run(9, 9, 9, checkCrc, forbidden) == PayloadResult::Unsupported && unknown.Position == 0, "unsupported method");

    // Scripted decoder tests the transport contract, not the codec itself.
    auto decode = [&, calls = 0u](unsigned char*, std::uint32_t size, unsigned char* out, std::uint32_t capacity) mutable {
        Require(capacity >= 9, "decoder output capacity");
        if (calls++ == 0)
        {
            Require(size == 2, "first compressed range");
            std::copy_n(check.data(), 3, out);
            return InflateStep{InflateResult::More, 2, 3};
        }
        Require(size == 0, "drain after consuming input");
        std::copy_n(check.data() + 3, 6, out);
        return InflateStep{InflateResult::End, 0, 6};
    };
    Fixture deflated("ab");
    Require(deflated.Run(8, 2, 9, checkCrc, decode) == PayloadResult::Success && deflated.Destination == check, "decoder drain and exact output");
    Fixture overflow("ab");
    Require(overflow.Run(8, 2, 8, checkCrc, decode) == PayloadResult::Invalid && overflow.Destination.size() == 3, "reject oversized chunk before write");
    Fixture shortOutput("ab");
    Require(shortOutput.Run(8, 2, 10, checkCrc, decode) == PayloadResult::Invalid, "short decoded output");
    Fixture trailing("abc");
    Require(trailing.Run(8, 3, 0, 0, [](auto*, auto, auto*, auto) { return InflateStep{InflateResult::End, 2, 0}; }) == PayloadResult::Invalid, "trailing compressed bytes");
    Fixture stall("ab");
    Require(stall.Run(8, 2, 0, 0, [](auto*, auto, auto*, auto) { return InflateStep{InflateResult::More, 0, 0}; }) == PayloadResult::Invalid, "decoder stall");
    Fixture corrupt("ab");
    Require(corrupt.Run(8, 2, 0, 0, [](auto*, auto, auto*, auto) { return InflateStep{InflateResult::Invalid, 0, 0}; }) == PayloadResult::Invalid, "decoder error");
    Fixture mem("ab");
    Require(mem.Run(8, 2, 0, 0, [](auto*, auto, auto*, auto) { return InflateStep{InflateResult::NoMemory, 0, 0}; }) == PayloadResult::NoMemory, "decoder memory error");
    Fixture excessive("ab");
    Require(excessive.Run(8, 2, 0, 0, [](auto*, auto, auto*, auto) { return InflateStep{InflateResult::End, 3, 0}; }) == PayloadResult::Invalid, "decoder input overreport");
    Fixture excessiveOutput("ab");
    Require(excessiveOutput.Run(8, 2, 0, 0, [](auto*, auto, auto*, auto cap) { return InflateStep{InflateResult::End, 2, cap + 1}; }) == PayloadResult::Invalid, "decoder output overreport");
#ifdef ZIP_WIDE_TEST_SYSTEM_ZLIB
    // Optional real raw-DEFLATE test using the local system zlib. The normal
    // Windows standalone contract test does not require an external library.
    const unsigned char raw[] = {0x33,0x34,0x32,0x36,0x31,0x35,0x33,0xb7,0xb0,0x04,0x00};
    auto runRaw = [&](std::string bytes, std::uint64_t size, PayloadResult expected) {
        z_stream stream{};
        Require(inflateInit2(&stream, -15) == Z_OK, "raw inflater init");
        Fixture fixture(std::move(bytes));
        const auto result = fixture.Run(8, fixture.Source.size(), size, checkCrc,
            [&](unsigned char* in, std::uint32_t inSize, unsigned char* out, std::uint32_t outSize) {
                stream.next_in = in; stream.avail_in = inSize;
                stream.next_out = out; stream.avail_out = outSize;
                const int code = inflate(&stream, Z_NO_FLUSH);
                return InflateStep{code == Z_STREAM_END ? InflateResult::End : code == Z_OK ? InflateResult::More : InflateResult::Invalid,
                                   inSize - stream.avail_in, outSize - stream.avail_out};
            });
        Require(inflateEnd(&stream) == Z_OK, "raw inflater cleanup");
        Require(result == expected && (result != PayloadResult::Success || fixture.Destination == check), "actual raw-DEFLATE stream");
    };
    const std::string compressed(reinterpret_cast<const char*>(raw), sizeof(raw));
    runRaw(compressed, 9, PayloadResult::Success);
    runRaw(compressed.substr(0, compressed.size() - 1), 9, PayloadResult::Invalid);
    runRaw(compressed + 'x', 9, PayloadResult::Invalid);
    runRaw(compressed, 8, PayloadResult::Invalid);
    std::puts("PASS: actual raw-DEFLATE, truncated stream, trailing data and output limit (system zlib).");
#endif
    std::puts("PASS: ZIP wide payload bounds, exact bytes, CRC, cancellation and decoder/sink contracts.");
}

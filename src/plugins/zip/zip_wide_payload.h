// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <array>
#include <cstdint>

namespace ZipWide
{
enum class PayloadResult { Success, Invalid, Unsupported, ReadFailed, OutputFailed, Cancelled, CrcMismatch, NoMemory };
enum class InflateResult { More, End, Invalid, NoMemory };
struct InflateStep
{
    InflateResult Result;
    std::uint32_t Consumed;
    std::uint32_t Produced;
};

// Read must supply exactly the requested bytes. The inflater consumes and
// produces at most the supplied capacities, without retaining their pointers.
// Write accepts provisional output only; the caller completes the member
// after Success and successful decoder teardown. All failures invalidate it.
// Separate 64-bit counters avoid the SDK zlib stream's 32-bit total counters.
template<class Read, class Write, class Continue, class Crc, class Inflate>
PayloadResult TransferPayload(unsigned method, std::uint64_t packed, std::uint64_t unpacked,
                              std::uint32_t expectedCrc, Read read, Write write,
                              Continue keepGoing, Crc updateCrc, Inflate inflate, bool verifyCrc = true)
{
    constexpr std::uint32_t chunk = 32768;
    if (method != 0 && method != 8)
        return PayloadResult::Unsupported;
    if (method == 0 && packed != unpacked)
        return PayloadResult::Invalid;

    std::array<unsigned char, chunk> input{};
    std::array<unsigned char, chunk> output{};
    std::uint64_t remaining = packed;
    std::uint64_t written = 0;
    std::uint32_t crc = 0;
    auto emit = [&](const unsigned char* data, std::uint32_t size) {
        if (size > unpacked - written)
            return PayloadResult::Invalid;
        if (size != 0)
        {
            crc = updateCrc(data, size, crc);
            if (!write(data, size))
                return PayloadResult::OutputFailed;
            written += size;
        }
        return PayloadResult::Success;
    };
    auto readChunk = [&](std::uint32_t& size) {
        size = remaining < chunk ? static_cast<std::uint32_t>(remaining) : chunk;
        if (size != 0 && !read(input.data(), size))
            return false;
        remaining -= size;
        return true;
    };

    if (method == 0)
    {
        while (remaining != 0)
        {
            if (!keepGoing())
                return PayloadResult::Cancelled;
            std::uint32_t size = 0;
            if (!readChunk(size))
                return PayloadResult::ReadFailed;
            const auto result = emit(input.data(), size);
            if (result != PayloadResult::Success)
                return result;
        }
    }
    else
    {
        std::uint32_t available = 0;
        std::uint32_t position = 0;
        for (;;)
        {
            if (!keepGoing())
                return PayloadResult::Cancelled;
            if (available == 0)
            {
                position = 0;
                if (!readChunk(available))
                    return PayloadResult::ReadFailed;
            }
            // Zero input is legal while draining pending decoder output.
            const auto step = inflate(input.data() + position, available, output.data(), chunk);
            if (step.Result == InflateResult::NoMemory)
                return PayloadResult::NoMemory;
            if ((step.Result != InflateResult::More && step.Result != InflateResult::End) ||
                step.Consumed > available || step.Produced > chunk)
                return PayloadResult::Invalid;
            available -= step.Consumed;
            position += step.Consumed;
            if (step.Result == InflateResult::End && (available != 0 || remaining != 0))
                return PayloadResult::Invalid; // trailing bytes in declared compressed range
            if (step.Result == InflateResult::More && step.Consumed == 0 && step.Produced == 0)
                return PayloadResult::Invalid; // truncated stream or decoder stall
            const auto result = emit(output.data(), step.Produced);
            if (result != PayloadResult::Success)
                return result;
            if (step.Result == InflateResult::End)
                break;
        }
    }
    if (written != unpacked)
        return PayloadResult::Invalid;
    if (verifyCrc && crc != expectedCrc)
        return PayloadResult::CrcMismatch;
    return keepGoing() ? PayloadResult::Success : PayloadResult::Cancelled;
}
} // namespace ZipWide

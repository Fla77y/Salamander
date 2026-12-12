// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace ZipWide
{
constexpr std::array<std::uint32_t, 256> MakeZipCryptoCrcTable()
{
    std::array<std::uint32_t, 256> table{};
    for (std::uint32_t i = 0; i < table.size(); ++i)
    {
        std::uint32_t crc = i;
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1u) ? 0xedb88320u : 0u);
        table[i] = crc;
    }
    return table;
}
inline constexpr auto ZipCryptoCrcTable = MakeZipCryptoCrcTable();

// Traditional ZIP encryption is for compatibility only, not authentication.
// A matching header byte is provisional; the decoder must still verify CRC
// and exact output size. The caller supplies explicit password bytes, never
// implicit ACP/OEM conversions, and owns the password's lifetime.
class ZipCrypto
{
    std::uint32_t Keys[3]{};
    bool Ready = false;

    void Clear() noexcept
    {
        volatile std::uint32_t* keys = Keys;
        for (unsigned i = 0; i < 3; ++i)
            keys[i] = 0;
        Ready = false;
    }
    static std::uint32_t Update(std::uint32_t crc, unsigned char byte) noexcept
    {
        return (crc >> 8) ^ ZipCryptoCrcTable[(crc ^ byte) & 255u];
    }
    void UpdateKeys(unsigned char byte) noexcept
    {
        Keys[0] = Update(Keys[0], byte);
        Keys[1] = (Keys[1] + (Keys[0] & 255u)) * 134775813u + 1u;
        Keys[2] = Update(Keys[2], static_cast<unsigned char>(Keys[1] >> 24));
    }
    unsigned char DecodeByte(unsigned char encrypted) noexcept
    {
        const std::uint32_t temp = (Keys[2] & 0xffffu) | 2u;
        // ZipCrypto uses only the low byte of the shifted product. Mask it
        // explicitly before narrowing, including in MSVC /RTCc builds.
        const auto plain = static_cast<unsigned char>((encrypted ^ ((temp * (temp ^ 1u)) >> 8)) & 0xffu);
        UpdateKeys(plain);
        return plain;
    }

public:
    static constexpr unsigned HeaderSize = 12;
    ZipCrypto() = default;
    ~ZipCrypto() { Clear(); }
    ZipCrypto(const ZipCrypto&) = delete;
    ZipCrypto& operator=(const ZipCrypto&) = delete;

    bool Open(std::string_view password, const unsigned char (&header)[HeaderSize], unsigned char check) noexcept
    {
        Clear();
        Keys[0] = 0x12345678u; Keys[1] = 0x23456789u; Keys[2] = 0x34567890u;
        for (const char byte : password)
            UpdateKeys(static_cast<unsigned char>(byte));
        unsigned char last = 0;
        for (const auto byte : header)
            last = DecodeByte(byte);
        if (last != check)
        {
            Clear();
            return false;
        }
        Ready = true;
        return true;
    }

    bool Decode(unsigned char* data, std::uint32_t size) noexcept
    {
        if (!Ready || (!data && size))
            return false;
        for (std::uint32_t i = 0; i < size; ++i)
            data[i] = DecodeByte(data[i]);
        return true;
    }
};
} // namespace ZipWide

// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/plugins/zip/zip_wide_zipcrypto.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

static void Require(bool condition, const char* message)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

int main()
{
    // Fixed independent reference ciphertexts: eleven header bytes 0..10,
    // then the CRC high byte (CB) or DOS time high byte (12), then payload.
    const unsigned char header[12] = {0x19,0x57,0x4e,0x4d,0x8e,0xbd,0x97,0x73,0x4c,0x7d,0x10,0x62};
    unsigned char stored[] = {0x64,0x36,0x89,0x8a,0xa0,0x40,0xb1,0x74,0x65};
    ZipWide::ZipCrypto crypto;
    Require(!crypto.Decode(stored, sizeof(stored)), "no decode before header check");
    Require(!crypto.Open("wrong", header, 0xcb), "wrong password rejected");
    Require(!crypto.Decode(stored, sizeof(stored)), "failed header leaves no active state");
    Require(crypto.Open("fixture-password", header, 0xcb), "correct password and CRC check byte");
    Require(crypto.Decode(stored, 4) && crypto.Decode(stored + 4, 5) && std::memcmp(stored, "123456789", 9) == 0, "streaming stored decryption");
    const unsigned char timeHeader[12] = {0x19,0x57,0x4e,0x4d,0x8e,0xbd,0x97,0x73,0x4c,0x7d,0x10,0xbb};
    unsigned char compressed[] = {0x92,0xc9,0x62,0x3d,0x71,0xff,0x2d,0x9a,0x1e,0xab,0x35};
    const unsigned char raw[] = {0x33,0x34,0x32,0x36,0x31,0x35,0x33,0xb7,0xb0,0x04,0x00};
    Require(!crypto.Open("fixture-password", timeHeader, 0xcb), "descriptor uses time, not CRC");
    Require(crypto.Open("fixture-password", timeHeader, 0x12) && crypto.Decode(compressed, sizeof(compressed)) &&
            std::memcmp(compressed, raw, sizeof(raw)) == 0, "descriptor raw deflate decryption");
    const unsigned char emptyHeader[12] = {0xab,0x1b,0x61,0x57,0x9b,0xe2,0x47,0x09,0x8b,0xee,0x80,0xbe};
    unsigned char emptyPasswordData[] = {0xa7,0x55,0x9b,0xca,0xb6,0x96,0x2b,0xa9,0xb3};
    Require(crypto.Open({}, emptyHeader, 0xcb) && crypto.Decode(emptyPasswordData, sizeof(emptyPasswordData)) &&
            std::memcmp(emptyPasswordData, "123456789", 9) == 0, "explicit empty password bytes");
    std::puts("PASS: ZIP traditional encryption reference vectors, header validation and streaming decryption.");
}

// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../src/plugins/pictview/WicImageClipboard.h"
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace {
using Bytes = std::vector<std::uint8_t>;
using pictview::wic::DecodedImage;
using pictview::wic::ParseClipboardDib;

Bytes MakeDib(LONG width, LONG height, WORD bits, DWORD compression,
              DWORD colors, const Bytes& table, const Bytes& pixels)
{
    BITMAPINFOHEADER h{};
    h.biSize = sizeof(h);
    h.biWidth = width;
    h.biHeight = height;
    h.biPlanes = 1;
    h.biBitCount = bits;
    h.biCompression = compression;
    h.biClrUsed = colors;
    h.biSizeImage = static_cast<DWORD>(pixels.size());
    Bytes bytes(sizeof(h));
    std::memcpy(bytes.data(), &h, sizeof(h));
    bytes.insert(bytes.end(), table.begin(), table.end());
    bytes.insert(bytes.end(), pixels.begin(), pixels.end());
    return bytes;
}

bool Expect(const char* label, const Bytes& dib, UINT w, UINT h, const Bytes& expected)
{
    DecodedImage result;
    const HRESULT hr = ParseClipboardDib(dib.data(), dib.size(), result);
    const bool ok = hr == S_OK && result.width == w && result.height == h &&
                    result.stride == w * 4 && result.bgra == expected;
    std::printf("%s: %s (HRESULT=0x%08lX)\n", ok ? "PASS" : "FAIL", label,
                static_cast<unsigned long>(hr));
    return ok;
}
bool Reject(const char* label, const Bytes& dib)
{
    DecodedImage result;
    result.width = 9;
    result.height = 9;
    result.stride = 4;
    result.bgra = {1,2,3,4};
    const HRESULT hr = ParseClipboardDib(dib.data(), dib.size(), result);
    const bool ok = hr == E_INVALIDARG && result.width == 0 &&
                    result.height == 0 && result.bgra.empty();
    std::printf("%s: %s (HRESULT=0x%08lX)\n", ok ? "PASS" : "FAIL", label,
                static_cast<unsigned long>(hr));
    return ok;
}
}
int main()
{
    const Bytes palette{0,0,0,99, 0,0,255,1, 0,255,0,2, 255,0,0,3};
    const Bytes black{0,0,0,255}, red{0,0,255,255}, green{0,255,0,255};
    Bytes rg = red;
    rg.insert(rg.end(), green.begin(), green.end());
    Bytes rb = red;
    rb.insert(rb.end(), black.begin(), black.end());
    bool ok = true;
    const Bytes twoColors(palette.begin(), palette.begin()+8);
    ok &= Expect("1bpp MSB + row padding", MakeDib(2,-1,1,BI_RGB,0,twoColors,{0x80,0xCC,0xCC,0xCC}),2,1,rb);
    ok &= Expect("4bpp high nibble first", MakeDib(2,-1,4,BI_RGB,4,palette,{0x12,0xCC,0xCC,0xCC}),2,1,rg);
    ok &= Expect("8bpp explicit palette", MakeDib(2,1,8,BI_RGB,4,palette,{1,2,0xCC,0xCC}),2,1,rg);
    ok &= Reject("4bpp invalid index", MakeDib(2,1,4,BI_RGB,4,palette,{0x14,0,0,0}));
    ok &= Reject("8bpp truncated row", MakeDib(2,1,8,BI_RGB,4,palette,{1,2,0}));
    ok &= Expect("RGB555", MakeDib(2,-1,16,BI_RGB,0,{}, {0x00,0x7C,0xE0,0x03}),2,1,rg);
    const Bytes rgb565{0x00,0xF8,0,0, 0xE0,0x07,0,0, 0x1F,0,0,0};
    ok &= Expect("RGB565 external masks", MakeDib(2,1,16,BI_BITFIELDS,0,rgb565,{0,0xF8,0xE0,0x07}),2,1,rg);
    auto overlapping = rgb565;
    overlapping[4] = 0;
    overlapping[5] = 0xF8;
    ok &= Reject("overlapping masks", MakeDib(2,1,16,BI_BITFIELDS,0,overlapping,{0,0xF8,0xE0,0x07}));
    auto discontinuous = rgb565;
    discontinuous[0] = 1;
    ok &= Reject("noncontiguous masks", MakeDib(2,1,16,BI_BITFIELDS,0,discontinuous,{0,0xF8,0xE0,0x07}));
    const Bytes masks32{0,0,255,0, 0,255,0,0, 255,0,0,0};
    ok &= Expect("32bpp masks ignore alpha",MakeDib(2,-1,32,BI_BITFIELDS,0,masks32,{0,0,255,7,0,255,0,9}),2,1,rg);
    const Bytes rle8{0,3,1,2,1,0xCC, 0,0, 0,2,1,0, 1,2, 0,1};
    const Bytes expected8{0,0,0,255, 0,255,0,255, 0,0,0,255,
                          0,0,255,255, 0,255,0,255, 0,0,255,255};
    ok &= Expect("RLE8 absolute odd padding delta and EOB", MakeDib(3,2,8,BI_RLE8,4,palette,rle8),3,2,expected8);
    const Bytes rle4{0,5,0x12,0x12,0x10,0xCC, 0,1};
    const Bytes expected4{0,0,255,255, 0,255,0,255, 0,0,255,255, 0,255,0,255, 0,0,255,255};
    ok &= Expect("RLE4 absolute nibble and word padding", MakeDib(5,1,4,BI_RLE4,4,palette,rle4),5,1,expected4);
    ok &= Expect("RLE4 encoded alternating run", MakeDib(2,1,4,BI_RLE4,4,palette,{2,0x12,0,1}),2,1,rg);
    ok &= Reject("RLE8 run past row", MakeDib(2,1,8,BI_RLE8,4,palette,{3,1,0,1}));
    ok &= Reject("RLE8 invalid palette", MakeDib(2,1,8,BI_RLE8,4,palette,{2,4,0,1}));
    ok &= Reject("RLE8 truncated EOB", MakeDib(2,1,8,BI_RLE8,4,palette,{2,1,0}));
    ok &= Reject("top-down RLE", MakeDib(2,-1,8,BI_RLE8,4,palette,{2,1,0,1}));
    BITMAPV5HEADER v5{};
    v5.bV5Size = sizeof(v5);
    v5.bV5Width = 1;
    v5.bV5Height = -1;
    v5.bV5Planes = 1;
    v5.bV5BitCount = 32;
    v5.bV5Compression = BI_RGB;
    v5.bV5CSType = PROFILE_EMBEDDED;
    v5.bV5ProfileData = sizeof(v5)+4;
    v5.bV5ProfileSize = 4;
    Bytes packed(sizeof(v5));
    std::memcpy(packed.data(), &v5, sizeof(v5));
    packed.insert(packed.end(), {0,0,255,7,9,8,7,6});
    ok &= Expect("V5 profile follows pixel",packed,1,1,red);
    v5.bV5ProfileData = sizeof(v5)+2;
    std::memcpy(packed.data(), &v5, sizeof(v5));
    ok &= Reject("V5 profile overlaps pixels",packed);
    return ok ? 0 : 1;
}

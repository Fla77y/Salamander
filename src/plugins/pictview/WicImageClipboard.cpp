// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#include "WicImageClipboard.h"
#include "WicBitmapPresenter.h"

#include <climits>
#include <cstdint>
#include <limits>
#include <cstring>
#include <new>
#include <utility>

namespace pictview::wic
{
HRESULT PrepareClipboardDib(const DecodedImage& image,
                            std::vector<std::uint8_t>& dib) noexcept
{
    dib.clear();
    if (!image.width || !image.height || image.width > INT_MAX ||
        image.height > INT_MAX)
        return E_INVALIDARG;
    std::vector<std::uint8_t> opaque;
    const HRESULT hr = PrepareOpaqueBgra(image, opaque);
    if (FAILED(hr))
        return hr;

    if (opaque.size() > (std::numeric_limits<DWORD>::max)() ||
        opaque.size() > (std::numeric_limits<std::size_t>::max)() -
                          sizeof(BITMAPINFOHEADER))
        return E_INVALIDARG;

    try
    {
        std::vector<std::uint8_t> result(sizeof(BITMAPINFOHEADER) + opaque.size());
        BITMAPINFOHEADER header{};
        header.biSize = sizeof(header);
        header.biWidth = static_cast<LONG>(image.width);
        header.biHeight = -static_cast<LONG>(image.height);
        header.biPlanes = 1;
        header.biBitCount = 32;
        header.biCompression = BI_RGB;
        header.biSizeImage = static_cast<DWORD>(opaque.size());

        std::memcpy(result.data(), &header, sizeof(header));
        std::memcpy(result.data() + sizeof(header), opaque.data(), opaque.size());
        dib.swap(result);
        return S_OK;
    }
    catch (const std::bad_alloc&)
    {
        return E_OUTOFMEMORY;
    }
    catch (...)
    {
        return E_FAIL;
    }
}

namespace
{
struct DibChannel
{
    DWORD mask = 0;
    UINT shift = 0;
    DWORD range = 0;

    bool Initialize(DWORD value, WORD bits) noexcept
    {
        if (!value || (bits == 16 && (value & 0xFFFF0000u)))
            return false;
        mask = value;
        while ((value & 1u) == 0)
        {
            value >>= 1;
            ++shift;
        }
        // A valid channel occupies a contiguous run of bits.
        if ((value & (value + 1u)) != 0)
            return false;
        range = value;
        return true;
    }

    std::uint8_t Extract(DWORD pixel) const noexcept
    {
        const std::uint64_t component = (pixel & mask) >> shift;
        return static_cast<std::uint8_t>((component * 255 + range / 2) / range);
    }
};

void WritePaletteColor(std::uint8_t* dst, const std::uint8_t* palette,
                       UINT index) noexcept
{
    const auto* color = palette + static_cast<std::size_t>(index) * sizeof(RGBQUAD);
    dst[0] = color[0];
    dst[1] = color[1];
    dst[2] = color[2];
    dst[3] = 255;
}

// RLE coordinates start at the bottom-left. Initialize untouched pixels
// (delta escapes / early end of bitmap) to palette index zero.
bool DecodeDibRle(const std::uint8_t* stream, std::size_t size,
                  const std::uint8_t* palette, DWORD paletteCount,
                  bool fourBit, DecodedImage& image) noexcept
{
    for (std::size_t p = 0; p < image.bgra.size(); p += 4)
        WritePaletteColor(image.bgra.data() + p, palette, 0);

    UINT x = 0, y = 0;
    std::size_t pos = 0;
    while (size - pos >= 2)
    {
        const UINT count = stream[pos++];
        const UINT value = stream[pos++];
        if (!count && value == 1) // end of bitmap
            return true;
        if (y >= image.height)
            return false;
        if (!count && value == 0) // end of line
        {
            x = 0;
            ++y;
            continue;
        }
        if (!count && value == 2) // delta
        {
            if (size - pos < 2)
                return false;
            const UINT dx = stream[pos++];
            const UINT dy = stream[pos++];
            if (dx > image.width - x || dy >= image.height - y)
                return false;
            x += dx;
            y += dy;
            continue;
        }

        const UINT run = count ? count : value;
        if (run > image.width - x)
            return false;
        const std::size_t literalBytes = fourBit ? (run + 1) / 2 : run;
        const std::size_t paddedBytes = (literalBytes + 1) & ~std::size_t{1};
        if (!count && paddedBytes > size - pos)
            return false;

        auto* dst = image.bgra.data() +
            static_cast<std::size_t>(image.height - 1 - y) * image.stride +
            static_cast<std::size_t>(x) * 4;
        for (UINT i = 0; i < run; ++i)
        {
            const UINT packed = count ? value : stream[pos + (fourBit ? i / 2 : i)];
            const UINT index = fourBit ? ((packed >> ((1 - i % 2) * 4)) & 15) : packed;
            if (index >= paletteCount)
                return false;
            WritePaletteColor(dst + static_cast<std::size_t>(i) * 4, palette, index);
        }
        x += run;
        if (!count)
            pos += paddedBytes;
    }
    return false; // truncated stream, no end-of-bitmap escape
}
} // namespace

HRESULT ParseClipboardDib(const void* data, std::size_t size,
                          DecodedImage& output) noexcept
{
    output = {};
    if (!data || size < sizeof(BITMAPINFOHEADER))
        return E_INVALIDARG;

    BITMAPINFOHEADER header{};
    std::memcpy(&header, data, sizeof(header));
    if (header.biSize < sizeof(BITMAPINFOHEADER) ||
        header.biSize > size || header.biWidth <= 0 ||
        header.biHeight == 0 || header.biHeight == INT_MIN ||
        header.biPlanes != 1 ||
        (header.biBitCount != 1 && header.biBitCount != 4 &&
         header.biBitCount != 8 && header.biBitCount != 16 &&
         header.biBitCount != 24 && header.biBitCount != 32))
        return E_INVALIDARG;

    const bool bitfields = header.biCompression == BI_BITFIELDS;
    const bool rle = header.biCompression == BI_RLE4 || header.biCompression == BI_RLE8;
    if ((bitfields && header.biBitCount != 16 && header.biBitCount != 32) ||
        (rle && (header.biHeight < 0 ||
            header.biBitCount != (header.biCompression == BI_RLE4 ? 4 : 8))) ||
        (!bitfields && !rle && header.biCompression != BI_RGB))
        return E_INVALIDARG;

    const auto* bytes = static_cast<const std::uint8_t*>(data);
    std::size_t tableOffset = header.biSize;
    DibChannel red, green, blue;
    if (bitfields)
    {
        DWORD masks[3]{};
        // BITMAPINFOHEADER uses three external DWORDs; V2/V3/V4/V5
        // layouts embed those same RGB masks immediately after the prefix.
        if (header.biSize == sizeof(BITMAPINFOHEADER))
        {
            if (sizeof(masks) > size - tableOffset)
                return E_INVALIDARG;
            tableOffset += sizeof(masks);
        }
        else if (header.biSize != 52 && header.biSize != 56 &&
                 header.biSize != sizeof(BITMAPV4HEADER) &&
                 header.biSize != sizeof(BITMAPV5HEADER))
            return E_INVALIDARG;
        std::memcpy(masks, bytes + sizeof(BITMAPINFOHEADER), sizeof(masks));
        if ((masks[0] & masks[1]) || (masks[0] & masks[2]) || (masks[1] & masks[2]) ||
            !red.Initialize(masks[0], header.biBitCount) ||
            !green.Initialize(masks[1], header.biBitCount) ||
            !blue.Initialize(masks[2], header.biBitCount))
            return E_INVALIDARG;
    }

    const std::uint64_t width = static_cast<UINT>(header.biWidth);
    const UINT height = static_cast<UINT>(
        header.biHeight < 0 ? -header.biHeight : header.biHeight);
    constexpr std::uint64_t kLimit = 256ULL * 1024 * 1024;
    const std::uint64_t bits = static_cast<std::uint64_t>(header.biBitCount);
    const std::uint64_t inputStride = ((width * bits + 31) / 32) * 4;
    const std::uint64_t outputStride = width * 4;
    const std::uint64_t inputBytes = inputStride * height;
    const std::uint64_t outputBytes = outputStride * height;

    // A packed DIB stores its RGBQUAD table immediately after the header.
    // Even true-color DIBs may carry a palette for device optimization.
    const bool indexed = bits <= 8;
    const DWORD maxColors = indexed ? (DWORD{1} << header.biBitCount) : 0;
    const DWORD paletteCount = indexed && !header.biClrUsed ? maxColors : header.biClrUsed;
    if (indexed && paletteCount > maxColors)
        return E_INVALIDARG;
    const std::uint64_t paletteBytes = static_cast<std::uint64_t>(paletteCount) * sizeof(RGBQUAD);
    if (!width || !height || outputStride > (std::numeric_limits<UINT>::max)() ||
        outputBytes > kLimit || paletteBytes > size - tableOffset)
        return E_INVALIDARG;

    const std::size_t pixelOffset = tableOffset + static_cast<std::size_t>(paletteBytes);
    std::size_t available = size - pixelOffset;
    if (header.biSize == sizeof(BITMAPV5HEADER))
    {
        BITMAPV5HEADER v5{};
        std::memcpy(&v5, bytes, sizeof(v5));
        if (v5.bV5CSType == PROFILE_EMBEDDED || v5.bV5CSType == PROFILE_LINKED)
        {
            // In a packed DIB profile data follows the bitmap bits. Never
            // interpret it as pixels, dereference a linked path or load an ICC.
            const std::size_t start = v5.bV5ProfileData;
            if (!v5.bV5ProfileSize || start < pixelOffset || start > size ||
                v5.bV5ProfileSize > size - start)
                return E_INVALIDARG;
            available = start - pixelOffset;
        }
    }
    if (rle)
    {
        if (header.biSizeImage)
        {
            if (header.biSizeImage > available)
                return E_INVALIDARG;
            available = header.biSizeImage;
        }
        if (available > kLimit)
            return E_INVALIDARG;
    }
    else if (inputBytes > kLimit || inputBytes > available)
        return E_INVALIDARG;

    const auto* palette = bytes + tableOffset;
    const auto* pixels = bytes + pixelOffset;
    try
    {
        DecodedImage next;
        next.width = static_cast<UINT>(width);
        next.height = height;
        next.stride = static_cast<UINT>(outputStride);
        UINT colorCount = indexed ? paletteCount : (bits == 16 ? 32768u : 16777216u);
        if (bitfields)
        {
            const auto levels = [](const DibChannel& channel) noexcept -> UINT
            {
                return channel.range >= 255 ? 256u : static_cast<UINT>(channel.range + 1);
            };
            colorCount = levels(red) * levels(green) * levels(blue);
        }
        next.sourceColors = {colorCount, header.biBitCount, false};
        next.source.uncompressed = !rle;
        if (header.biXPelsPerMeter > 0 && header.biYPelsPerMeter > 0)
        {
            next.source.dpiX = static_cast<UINT>((static_cast<std::uint64_t>(header.biXPelsPerMeter) * 254 + 5000) / 10000);
            next.source.dpiY = static_cast<UINT>((static_cast<std::uint64_t>(header.biYPelsPerMeter) * 254 + 5000) / 10000);
        }
        next.bgra.resize(static_cast<std::size_t>(outputBytes));
        if (rle)
        {
            if (!DecodeDibRle(pixels, available, palette, paletteCount,
                              header.biCompression == BI_RLE4, next))
                return E_INVALIDARG;
            output = std::move(next);
            return S_OK;
        }
        for (UINT y = 0; y < height; ++y)
        {
            const UINT srcY = header.biHeight < 0 ? y : (height - 1 - y);
            const std::uint8_t* src = pixels + static_cast<std::size_t>(srcY * inputStride);
            std::uint8_t* dst = next.bgra.data() +
                                static_cast<std::size_t>(y * outputStride);
            for (UINT x = 0; x < next.width; ++x)
            {
                const std::size_t out = static_cast<std::size_t>(x) * 4;
                if (indexed)
                {
                    // Packed indices are stored most-significant bit/nibble first.
                    const UINT index = bits == 8 ? src[x] :
                        bits == 4 ? ((src[x / 2] >> ((1 - x % 2) * 4)) & 0x0F) :
                                    ((src[x / 8] >> (7 - x % 8)) & 0x01);
                    if (index >= paletteCount)
                        return E_INVALIDARG;
                    const auto* color = palette + static_cast<std::size_t>(index) * sizeof(RGBQUAD);
                    dst[out + 0] = color[0];
                    dst[out + 1] = color[1];
                    dst[out + 2] = color[2];
                }
                else if (bitfields)
                {
                    const std::size_t pixelBytes = static_cast<std::size_t>(bits / 8);
                    DWORD pixel = 0;
                    std::memcpy(&pixel, src + static_cast<std::size_t>(x) * pixelBytes,
                                pixelBytes);
                    dst[out + 0] = blue.Extract(pixel);
                    dst[out + 1] = green.Extract(pixel);
                    dst[out + 2] = red.Extract(pixel);
                }
                else if (bits == 16)
                {
                    // BI_RGB 16-bit pixels have the default RGB555 layout.
                    const std::size_t in = static_cast<std::size_t>(x) * 2;
                    const UINT pixel = src[in] | (static_cast<UINT>(src[in + 1]) << 8);
                    const auto expand5 = [](UINT channel) noexcept
                    {
                        return static_cast<std::uint8_t>((channel * 255 + 15) / 31);
                    };
                    dst[out + 0] = expand5(pixel & 31);
                    dst[out + 1] = expand5((pixel >> 5) & 31);
                    dst[out + 2] = expand5((pixel >> 10) & 31);
                }
                else
                {
                    const std::size_t in = static_cast<std::size_t>(x) *
                                           static_cast<std::size_t>(header.biBitCount / 8);
                    dst[out + 0] = src[in + 0];
                    dst[out + 1] = src[in + 1];
                    dst[out + 2] = src[in + 2];
                }
                dst[out + 3] = 255; // keep the existing opaque clipboard contract
            }
        }
        output = std::move(next);
        return S_OK;
    }
    catch (const std::bad_alloc&)
    {
        return E_OUTOFMEMORY;
    }
    catch (...)
    {
        return E_FAIL;
    }
}

HRESULT PasteImageFromClipboard(HWND owner, DecodedImage& output) noexcept
{
    output = {};
    if (!owner || !IsWindow(owner))
        return E_INVALIDARG;
    if (!OpenClipboard(owner))
    {
        const DWORD error = GetLastError();
        return HRESULT_FROM_WIN32(error ? error : ERROR_BUSY);
    }

    HRESULT result = HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED);
    // Prefer the existing DIB contract; try V5 if DIB cannot be decoded.
    const UINT formats[] = {CF_DIB, CF_DIBV5};
    for (UINT format : formats)
    {
        HANDLE handle = GetClipboardData(format);
        if (!handle)
            continue;
        const SIZE_T size = GlobalSize(handle);
        const void* data = GlobalLock(handle);
        if (data)
        {
            result = ParseClipboardDib(data, size, output);
            GlobalUnlock(handle);
        }
        else
        {
            const DWORD error = GetLastError();
            result = HRESULT_FROM_WIN32(error ? error : ERROR_INVALID_DATA);
        }
        if (SUCCEEDED(result))
            break;
    }
    CloseClipboard();
    return result;
}

HRESULT CopyImageToClipboard(HWND owner, const DecodedImage& image) noexcept
{
    if (!owner || !IsWindow(owner))
        return E_INVALIDARG;

    std::vector<std::uint8_t> dib;
    const HRESULT hr = PrepareClipboardDib(image, dib);
    if (FAILED(hr))
        return hr;

    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, dib.size());
    if (!memory)
        return E_OUTOFMEMORY;
    void* ptr = GlobalLock(memory);
    if (!ptr)
    {
        const DWORD error = GetLastError();
        GlobalFree(memory);
        return HRESULT_FROM_WIN32(error ? error : ERROR_NOT_ENOUGH_MEMORY);
    }
    std::memcpy(ptr, dib.data(), dib.size());
    GlobalUnlock(memory);

    if (!OpenClipboard(owner))
    {
        const DWORD error = GetLastError();
        GlobalFree(memory);
        return HRESULT_FROM_WIN32(error ? error : ERROR_BUSY);
    }

    HRESULT result = S_OK;
    if (!EmptyClipboard())
    {
        const DWORD error = GetLastError();
        result = HRESULT_FROM_WIN32(error ? error : ERROR_GEN_FAILURE);
    }
    else if (SetClipboardData(CF_DIB, memory))
    {
        // Windows now owns the HGLOBAL.
        memory = nullptr;
    }
    else
    {
        const DWORD error = GetLastError();
        result = HRESULT_FROM_WIN32(error ? error : ERROR_GEN_FAILURE);
    }
    CloseClipboard();
    if (memory)
        GlobalFree(memory);
    return result;
}
} // namespace pictview::wic

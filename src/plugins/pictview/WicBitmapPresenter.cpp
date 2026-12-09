// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "WicBitmapPresenter.h"

#include <algorithm>
#include <climits>
#include <limits>
#include <new>
#include <utility>

namespace pictview::wic
{
HRESULT PrepareOpaqueBgra(const DecodedImage& image,
                          std::vector<std::uint8_t>& opaque, COLORREF background) noexcept
{
    opaque.clear();
    const std::uint64_t stride = static_cast<std::uint64_t>(image.width) * 4;
    const std::uint64_t bytes = stride * image.height;
    if (!image.width || !image.height || stride > (std::numeric_limits<UINT>::max)() ||
        image.stride != stride || bytes > 256ULL * 1024 * 1024 ||
        image.bgra.size() != bytes)
        return E_INVALIDARG;

    try
    {
        // COLORREF is 0x00BBGGRR. Extract each byte without the narrowing
        // conversions inside the Win32 color macros (MSVC /RTCc).
        const unsigned backgroundChannels[] = {
            (background >> 16) & 0xFFu,
            (background >> 8) & 0xFFu,
            background & 0xFFu};
        std::vector<std::uint8_t> result(image.bgra);
        for (std::size_t i = 0; i < result.size(); i += 4)
        {
            const unsigned alpha = result[i + 3];
            for (unsigned channel = 0; channel < 3; ++channel)
                result[i + channel] = static_cast<std::uint8_t>(
                    (static_cast<unsigned>(result[i + channel]) * alpha +
                     backgroundChannels[channel] * (255U - alpha)) / 255U);
            result[i + 3] = 255;
        }
        opaque = std::move(result);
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

bool FitImage(UINT width, UINT height, const RECT& client, RECT& target,
              bool allowUpscale) noexcept
{
    target = {};
    const std::int64_t cw = static_cast<std::int64_t>(client.right) - client.left;
    const std::int64_t ch = static_cast<std::int64_t>(client.bottom) - client.top;
    // StretchDIBits accepts signed int extents. Bound the client extents
    // before multiplying by UINT source dimensions.
    if (!width || !height || cw <= 0 || ch <= 0 || cw > INT_MAX || ch > INT_MAX)
        return false;

    std::int64_t dw = cw;
    std::int64_t dh = ch;
    if (!allowUpscale && width <= cw && height <= ch)
    {
        dw = width;
        dh = height;
    }
    else if (cw * height <= ch * width)
        dh = std::max<std::int64_t>(1, cw * height / width);
    else
        dw = std::max<std::int64_t>(1, ch * width / height);
    const std::int64_t left = static_cast<std::int64_t>(client.left) + (cw - dw) / 2;
    const std::int64_t top = static_cast<std::int64_t>(client.top) + (ch - dh) / 2;
    if (left < INT_MIN || top < INT_MIN ||
        left + dw > INT_MAX || top + dh > INT_MAX)
        return false;
    target = {static_cast<LONG>(left), static_cast<LONG>(top),
              static_cast<LONG>(left + dw), static_cast<LONG>(top + dh)};
    return true;
}

HRESULT PaintOpaqueBgraAt(HDC dc, const RECT& dest, UINT width, UINT height,
                          UINT stride, const std::vector<std::uint8_t>& pixels) noexcept
{
    const std::uint64_t bytes = static_cast<std::uint64_t>(width) * height * 4;
    if (!dc || !width || !height || width > INT_MAX || height > INT_MAX ||
        stride != static_cast<std::uint64_t>(width) * 4 ||
        bytes > 256ULL * 1024 * 1024 || pixels.size() != bytes ||
        dest.right <= dest.left || dest.bottom <= dest.top)
        return E_INVALIDARG;

    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = static_cast<LONG>(width);
    info.bmiHeader.biHeight = -static_cast<LONG>(height);
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    const int previousMode = SetStretchBltMode(dc, HALFTONE);
    if (!previousMode)
    {
        const DWORD error = GetLastError();
        return error ? HRESULT_FROM_WIN32(error) : E_FAIL;
    }
    const int ret = StretchDIBits(dc, dest.left, dest.top,
                                  dest.right - dest.left, dest.bottom - dest.top,
                                  0, 0, static_cast<int>(width),
                                  static_cast<int>(height), pixels.data(),
                                  &info, DIB_RGB_COLORS, SRCCOPY);
    const DWORD error = ret == GDI_ERROR ? GetLastError() : ERROR_SUCCESS;
    SetStretchBltMode(dc, previousMode);
    if (ret == GDI_ERROR)
        return error ? HRESULT_FROM_WIN32(error) : E_FAIL;
    return S_OK;
}

HRESULT PaintImageAt(HDC dc, const RECT& dest, const DecodedImage& image) noexcept
{
    std::vector<std::uint8_t> pixels;
    const HRESULT hr = PrepareOpaqueBgra(image, pixels);
    if (FAILED(hr))
        return hr;
    return PaintOpaqueBgraAt(dc, dest, image.width, image.height,
                             image.stride, pixels);
}

HRESULT PaintImage(HDC dc, const RECT& client, const DecodedImage& image) noexcept
{
    RECT dest{};
    if (!FitImage(image.width, image.height, client, dest))
        return E_INVALIDARG;
    return PaintImageAt(dc, dest, image);
}
} // namespace pictview::wic

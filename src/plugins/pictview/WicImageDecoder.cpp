// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "WicImageDecoder.h"

#include <wincodec.h>
#include <wrl/client.h>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")

#include <cstdint>
#include <limits>
#include <new>
#include <utility>

namespace pictview::wic
{
namespace
{
constexpr std::uint64_t kBytesPerPixel = 4;
constexpr std::uint64_t kMaximumDecodedBytes = 256ULL * 1024 * 1024;

HRESULT Decode(const wchar_t* path, UINT frameIndex, DecodedImage& image, UINT* frameCount,
               std::uint64_t maxPixels, bool preferEmbedded, bool* embedded,
               ThumbnailCancel cancel, void* context)
{
    const auto cancelled = [&](UINT rows = 0) noexcept {
        return cancel && cancel(context, rows);
    };
    constexpr HRESULT cancellation = HRESULT_FROM_WIN32(ERROR_CANCELLED);
    if (cancelled())
        return cancellation;

    Microsoft::WRL::ComPtr<IWICImagingFactory> factory;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr,
                                  CLSCTX_INPROC_SERVER,
                                  IID_PPV_ARGS(factory.GetAddressOf()));
    if (FAILED(hr))
        return hr;

    if (cancelled())
        return cancellation;
    Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
    hr = factory->CreateDecoderFromFilename(path, nullptr, GENERIC_READ,
                                            WICDecodeMetadataCacheOnDemand,
                                            decoder.GetAddressOf());
    if (FAILED(hr))
        return hr;

    if (cancelled())
        return cancellation;
    UINT count = 0;
    hr = decoder->GetFrameCount(&count);
    if (FAILED(hr))
        return hr;
    if (frameIndex >= count)
        return HRESULT_FROM_WIN32(ERROR_INVALID_PARAMETER);

    if (cancelled())
        return cancellation;
    Microsoft::WRL::ComPtr<IWICBitmapFrameDecode> frame;
    hr = decoder->GetFrame(frameIndex, frame.GetAddressOf());
    if (FAILED(hr))
        return hr;

    if (cancelled())
        return cancellation;
    Microsoft::WRL::ComPtr<IWICBitmapSource> thumbnail;
    if (preferEmbedded)
    {
        if (FAILED(frame->GetThumbnail(thumbnail.GetAddressOf())))
        {
            thumbnail.Reset();
            if (cancelled())
                return cancellation;
            if (FAILED(decoder->GetThumbnail(thumbnail.GetAddressOf())))
                thumbnail.Reset();
        }
    }
    if (cancelled())
        return cancellation;
    IWICBitmapSource* source = thumbnail ? thumbnail.Get() : frame.Get();

    UINT width = 0;
    UINT height = 0;
    hr = source->GetSize(&width, &height);
    if (FAILED(hr))
        return hr;
    if (width == 0 || height == 0)
        return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);

    if (static_cast<std::uint64_t>(width) * height > maxPixels)
        return HRESULT_FROM_WIN32(ERROR_FILE_TOO_LARGE);

    // WIC CopyPixels uses UINT for both stride and byte count. Calculate
    // with 64 bits first; do not trust image dimensions or file metadata.
    const std::uint64_t stride = static_cast<std::uint64_t>(width) * kBytesPerPixel;
    if (stride > (std::numeric_limits<UINT>::max)() ||
        height > kMaximumDecodedBytes / stride)
        return HRESULT_FROM_WIN32(ERROR_FILE_TOO_LARGE);
    const std::uint64_t bytes = stride * height;
    if (bytes > (std::numeric_limits<UINT>::max)())
        return HRESULT_FROM_WIN32(ERROR_FILE_TOO_LARGE);

    if (cancelled())
        return cancellation;
    Microsoft::WRL::ComPtr<IWICFormatConverter> converter;
    hr = factory->CreateFormatConverter(converter.GetAddressOf());
    if (FAILED(hr))
        return hr;

    if (cancelled())
        return cancellation;
    // BGRA (not PBGRA) preserves straight alpha for later viewer operations.
    hr = converter->Initialize(source, GUID_WICPixelFormat32bppBGRA,
                               WICBitmapDitherTypeNone, nullptr, 0.0,
                               WICBitmapPaletteTypeCustom);
    if (FAILED(hr))
        return hr;

    if (cancelled())
        return cancellation;
    DecodedImage decoded;
    decoded.width = width;
    decoded.height = height;
    decoded.stride = static_cast<UINT>(stride);
    decoded.bgra.resize(static_cast<std::size_t>(bytes));

    if (cancel)
    {
        if (cancelled())
            return cancellation;
        // The size/stride limits above also ensure that these WICRect
        // coordinates fit INT and each strip's byte count fits UINT.
        // Keep the ordinary viewer's single CopyPixels path unchanged.
        constexpr UINT kRowsPerStrip = 16;
        for (UINT start = 0; start < height;)
        {
            const UINT remaining = height - start;
            const UINT rows = remaining < kRowsPerStrip ? remaining : kRowsPerStrip;
            WICRect rect{0, static_cast<INT>(start),
                         static_cast<INT>(width), static_cast<INT>(rows)};
            hr = converter->CopyPixels(&rect, decoded.stride,
                                       decoded.stride * rows,
                                       decoded.bgra.data() + static_cast<std::size_t>(start) * decoded.stride);
            if (FAILED(hr))
                return hr;
            start += rows;
            if (cancelled(start))
                return cancellation;
        }
    }
    else
    {
        hr = converter->CopyPixels(nullptr, decoded.stride,
                                   static_cast<UINT>(bytes), decoded.bgra.data());
        if (FAILED(hr))
            return hr;
    }

    image = std::move(decoded);
    if (frameCount)
        *frameCount = count;
    if (embedded)
        *embedded = thumbnail.Get() != nullptr;
    return S_OK;
}
} // namespace

HRESULT DecodeFrame(const wchar_t* path, UINT frameIndex, DecodedImage& output,
                    UINT* frameCount) noexcept
{
    output = {};
    if (frameCount)
        *frameCount = 0;
    if (path == nullptr || *path == L'\0')
        return E_INVALIDARG;

    try
    {
        return Decode(path, frameIndex, output, frameCount,
                      (std::numeric_limits<std::uint64_t>::max)(), false, nullptr,
                      nullptr, nullptr);
    }
    catch (const std::bad_alloc&)
    {
        output = {};
        return E_OUTOFMEMORY;
    }
    catch (...)
    {
        output = {};
        return E_FAIL;
    }
}

HRESULT DecodeFirstFrame(const wchar_t* path, DecodedImage& output) noexcept
{
    return DecodeFrame(path, 0, output);
}

HRESULT DecodeThumbnail(const wchar_t* path, DWORD maxMegapixels, bool preferEmbedded,
                        DecodedImage& output, bool& embedded,
                        ThumbnailCancel cancel, void* context) noexcept
{
    output = {};
    embedded = false;
    if (path == nullptr || *path == L'\0')
        return E_INVALIDARG;
    try
    {
        const auto maxPixels = static_cast<std::uint64_t>(maxMegapixels) * 1024 * 1024;
        return Decode(path, 0, output, nullptr, maxPixels, preferEmbedded, &embedded,
                      cancel, context);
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
} // namespace pictview::wic

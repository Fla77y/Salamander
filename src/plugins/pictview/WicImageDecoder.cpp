// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "WicImageDecoder.h"

#include <wincodec.h>
#include <icm.h>
#include <wrl/client.h>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "mscms.lib")

#include <algorithm>
#include <array>
#include <cstdint>
#include <cmath>
#include <cwchar>
#include <limits>
#include <iterator>
#include <new>
#include <utility>

namespace pictview::wic
{
namespace
{
constexpr std::uint64_t kBytesPerPixel = 4;
constexpr std::uint64_t kMaximumDecodedBytes = 256ULL * 1024 * 1024;

// The title describes the source format, not the always-32-bit BGRA
// conversion buffer. Unrecognized formats report depth rather than an
// invented number of colors. Palette count is the actual palette capacity.
ImageColorDescription DescribeSourceColors(IWICImagingFactory& factory,
                                           IWICBitmapSource& source) noexcept
{
    using Microsoft::WRL::ComPtr;
    ImageColorDescription result;
    WICPixelFormatGUID format{};
    if (FAILED(source.GetPixelFormat(&format)))
        return result;

    ComPtr<IWICComponentInfo> component;
    ComPtr<IWICPixelFormatInfo> info;
    if (SUCCEEDED(factory.CreateComponentInfo(format, component.GetAddressOf())) &&
        SUCCEEDED(component->QueryInterface(IID_PPV_ARGS(info.GetAddressOf()))))
        info->GetBitsPerPixel(&result.bitsPerPixel);

    if (format == GUID_WICPixelFormat1bppIndexed ||
        format == GUID_WICPixelFormat2bppIndexed ||
        format == GUID_WICPixelFormat4bppIndexed ||
        format == GUID_WICPixelFormat8bppIndexed)
    {
        ComPtr<IWICPalette> palette;
        if (SUCCEEDED(factory.CreatePalette(palette.GetAddressOf())) &&
            SUCCEEDED(source.CopyPalette(palette.Get())))
            palette->GetColorCount(&result.colorCount);
    }
    else if (format == GUID_WICPixelFormatBlackWhite ||
             format == GUID_WICPixelFormat2bppGray ||
             format == GUID_WICPixelFormat4bppGray ||
             format == GUID_WICPixelFormat8bppGray ||
             format == GUID_WICPixelFormat16bppGray)
    {
        result.grayscale = true;
        const UINT bits = format == GUID_WICPixelFormatBlackWhite ? 1 :
            format == GUID_WICPixelFormat2bppGray ? 2 :
            format == GUID_WICPixelFormat4bppGray ? 4 :
            format == GUID_WICPixelFormat8bppGray ? 8 : 16;
        result.bitsPerPixel = bits;
        result.colorCount = 1U << bits;
    }
    else if (format == GUID_WICPixelFormat16bppBGR555 ||
             format == GUID_WICPixelFormat16bppBGRA5551)
        result.colorCount = 32768;
    else if (format == GUID_WICPixelFormat16bppBGR565)
        result.colorCount = 65536;
    else if (format == GUID_WICPixelFormat24bppBGR ||
             format == GUID_WICPixelFormat24bppRGB ||
             format == GUID_WICPixelFormat32bppBGR ||
             format == GUID_WICPixelFormat32bppBGRA ||
             format == GUID_WICPixelFormat32bppPBGRA ||
             format == GUID_WICPixelFormat32bppRGBA ||
             format == GUID_WICPixelFormat32bppPRGBA)
        result.colorCount = 16777216;
    else if (format == GUID_WICPixelFormat32bppCMYK ||
             format == GUID_WICPixelFormat64bppCMYK)
        result.cmyk = true;
    return result;
}

bool ReadExifUnsigned(IWICMetadataQueryReader& reader, const wchar_t* name, UINT& result) noexcept
{
    PROPVARIANT value{};
    const HRESULT hr = reader.GetMetadataByName(name, &value);
    const bool valid = SUCCEEDED(hr) && (value.vt == VT_UI2 || value.vt == VT_UI4);
    if (valid)
        result = value.vt == VT_UI2 ? value.uiVal : value.ulVal;
    PropVariantClear(&value);
    return valid;
}

// Read optional source properties while the actual decoder/frame is alive.
// The separately observed file length is a read-only snapshot of the exact
// UTF-16 pathname, not a guarantee against concurrent external replacement.
void ObserveFileSize(const wchar_t* path, ImageSourceDescription& result) noexcept
{
    HANDLE file = CreateFileW(path, FILE_READ_ATTRIBUTES,
                              FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                              nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return;
    LARGE_INTEGER size{};
    if (GetFileSizeEx(file, &size) && size.QuadPart >= 0)
    {
        result.fileSizeKnown = true;
        result.fileBytes = static_cast<std::uint64_t>(size.QuadPart);
    }
    CloseHandle(file);
}

template <std::size_t N>
void CopyProperty(wchar_t (&destination)[N], const wchar_t* value) noexcept
{
    if (!value)
        return;
    const auto length = wcsnlen_s(value, N);
    if (length < N)
        std::copy_n(value, length + 1, destination);
}

UINT PropertyDpi(double value) noexcept
{
    if (!std::isfinite(value) || value < 0.5 ||
        value > static_cast<double>((std::numeric_limits<UINT>::max)()) - 0.5)
        return 0;
    return static_cast<UINT>(value + 0.5);
}

bool ReadImageComment(IWICMetadataQueryReader& reader, const wchar_t* name,
                      ImageSourceDescription& result) noexcept
{
    PROPVARIANT value{};
    if (SUCCEEDED(reader.GetMetadataByName(name, &value)))
    {
        if (value.vt == VT_LPWSTR)
            CopyProperty(result.comment, value.pwszVal);
        else if (value.vt == VT_LPSTR && value.pszVal)
        {
            // Legacy EXIF descriptions can be ASCII. Do not guess the
            // encoding of arbitrary non-ASCII byte-valued metadata.
            std::size_t length = 0;
            while (length < std::size(result.comment) && value.pszVal[length] &&
                   static_cast<unsigned char>(value.pszVal[length]) < 128)
                ++length;
            if (length < std::size(result.comment) && !value.pszVal[length])
                for (std::size_t i = 0; i <= length; ++i)
                    result.comment[i] = static_cast<wchar_t>(value.pszVal[i]);
        }
    }
    PropVariantClear(&value);
    return result.comment[0] != 0;
}

ImageSourceDescription DescribeImageSource(IWICBitmapDecoder& decoder,
                                           IWICBitmapFrameDecode& frame) noexcept
{
    using Microsoft::WRL::ComPtr;
    ImageSourceDescription result;
    double x = 0, y = 0;
    if (SUCCEEDED(frame.GetResolution(&x, &y)))
    {
        result.dpiX = PropertyDpi(x);
        result.dpiY = PropertyDpi(y);
    }
    GUID format{};
    if (SUCCEEDED(decoder.GetContainerFormat(&format)))
    {
        if (format == GUID_ContainerFormatBmp)
            CopyProperty(result.format, L"BMP");
        else if (format == GUID_ContainerFormatJpeg)
        {
            CopyProperty(result.format, L"JPEG");
            CopyProperty(result.compression, L"JPEG");
            result.exifKind = ImageExifKind::Jpeg;
        }
        else if (format == GUID_ContainerFormatPng)
        {
            CopyProperty(result.format, L"PNG");
            CopyProperty(result.compression, L"Deflate");
        }
        else if (format == GUID_ContainerFormatGif)
        {
            CopyProperty(result.format, L"GIF");
            CopyProperty(result.compression, L"LZW");
        }
        else if (format == GUID_ContainerFormatTiff)
        {
            CopyProperty(result.format, L"TIFF");
            result.exifKind = ImageExifKind::Tiff;
        }
        else if (format == GUID_ContainerFormatIco)
            CopyProperty(result.format, L"ICO");
        else if (format == GUID_ContainerFormatWmp)
            CopyProperty(result.format, L"JPEG XR");
    }
    if (!result.format[0])
    {
        ComPtr<IWICBitmapDecoderInfo> info;
        UINT length = 0;
        if (SUCCEEDED(decoder.GetDecoderInfo(info.GetAddressOf())) &&
            FAILED(info->GetFriendlyName(static_cast<UINT>(std::size(result.format)),
                                        result.format, &length)))
            result.format[0] = 0;
    }
    ComPtr<IWICMetadataQueryReader> reader;
    if (SUCCEEDED(frame.GetMetadataQueryReader(reader.GetAddressOf())))
    {
        if (format == GUID_ContainerFormatTiff)
        {
            UINT compression = 0;
            if (ReadExifUnsigned(*reader.Get(), L"/ifd/{ushort=259}", compression))
            {
                switch (compression)
                {
                case 1: result.uncompressed = true; break;
                case 2: CopyProperty(result.compression, L"CCITT RLE"); break;
                case 3: CopyProperty(result.compression, L"CCITT T.4"); break;
                case 4: CopyProperty(result.compression, L"CCITT T.6"); break;
                case 5: CopyProperty(result.compression, L"LZW"); break;
                case 6: case 7: CopyProperty(result.compression, L"JPEG"); break;
                case 8: case 32946: CopyProperty(result.compression, L"Deflate"); break;
                case 32773: CopyProperty(result.compression, L"PackBits"); break;
                default: break;
                }
            }
            ReadImageComment(*reader.Get(), L"/ifd/{ushort=270}", result);
        }
        else if (format == GUID_ContainerFormatJpeg)
        {
            if (!ReadImageComment(*reader.Get(), L"/com/Text", result))
                ReadImageComment(*reader.Get(), L"/app1/ifd/{ushort=270}", result);
        }
        else if (format == GUID_ContainerFormatPng)
            ReadImageComment(*reader.Get(), L"/tEXt/{str=Comment}", result);
    }
    result.format[std::size(result.format) - 1] = 0;
    return result;
}

WICBitmapTransformOptions GetExifOrientation(IWICBitmapDecoder& decoder,
                                             IWICBitmapFrameDecode& frame,
                                             UINT width, UINT height) noexcept
{
    GUID format{};
    Microsoft::WRL::ComPtr<IWICMetadataQueryReader> reader;
    if (FAILED(decoder.GetContainerFormat(&format)) ||
        (format != GUID_ContainerFormatJpeg && format != GUID_ContainerFormatTiff) ||
        FAILED(frame.GetMetadataQueryReader(reader.GetAddressOf())))
        return WICBitmapTransformRotate0;

    const bool jpeg = format == GUID_ContainerFormatJpeg;
    UINT orientation = 0;
    if (!ReadExifUnsigned(*reader.Get(), jpeg ? L"/app1/ifd/{ushort=274}" : L"/ifd/{ushort=274}", orientation) ||
        orientation < 2 || orientation > 8)
        return WICBitmapTransformRotate0;

    // Keep the legacy guard against stale orientation after a crop or rotation.
    UINT exifWidth = 0, exifHeight = 0;
    const wchar_t* widthTag = jpeg ? L"/app1/ifd/exif/{ushort=40962}" : L"/ifd/exif/{ushort=40962}";
    const wchar_t* heightTag = jpeg ? L"/app1/ifd/exif/{ushort=40963}" : L"/ifd/exif/{ushort=40963}";
    if (ReadExifUnsigned(*reader.Get(), widthTag, exifWidth) &&
        ReadExifUnsigned(*reader.Get(), heightTag, exifHeight) &&
        (exifWidth != width || exifHeight != height || exifWidth < exifHeight))
        return WICBitmapTransformRotate0;
    switch (orientation)
    {
    case 2: return WICBitmapTransformFlipHorizontal;
    case 3: return WICBitmapTransformRotate180;
    case 4: return WICBitmapTransformFlipVertical;
    // The WIC rotator applies the horizontal flip before the rotation.
    case 5: return static_cast<WICBitmapTransformOptions>(WICBitmapTransformRotate270 | WICBitmapTransformFlipHorizontal);
    case 6: return WICBitmapTransformRotate90;
    case 7: return static_cast<WICBitmapTransformOptions>(WICBitmapTransformRotate90 | WICBitmapTransformFlipHorizontal);
    case 8: return WICBitmapTransformRotate270;
    default: return WICBitmapTransformRotate0;
    }
}

// Read only frame-local embedded ICC profiles. An embedded preview may
// have a different color space from its parent, so never reuse that profile
// for the preview. Missing or unsupported profiles retain unmanaged decoding.
bool TryCreateColorTransform(IWICImagingFactory& factory, IWICBitmapFrameDecode& frame,
                             Microsoft::WRL::ComPtr<IWICColorTransform>& transform)
{
    constexpr UINT kMaxContexts = 16;
    UINT count = 0;
    if (FAILED(frame.GetColorContexts(0, nullptr, &count)) ||
        count == 0 || count > kMaxContexts)
        return false;

    std::array<Microsoft::WRL::ComPtr<IWICColorContext>, kMaxContexts> contexts;
    std::array<IWICColorContext*, kMaxContexts> pointers{};
    for (UINT i = 0; i < count; ++i)
    {
        if (FAILED(factory.CreateColorContext(contexts[i].GetAddressOf())))
            return false;
        pointers[i] = contexts[i].Get();
    }
    UINT actual = 0;
    if (FAILED(frame.GetColorContexts(count, pointers.data(), &actual)) || actual > count)
        return false;

    IWICColorContext* source = nullptr;
    for (UINT i = 0; i < actual; ++i)
    {
        WICColorContextType type{};
        if (SUCCEEDED(contexts[i]->GetType(&type)) && type == WICColorContextProfile)
        {
            source = contexts[i].Get();
            break;
        }
    }
    if (!source)
        return false;

    // Obtain the registered standard sRGB profile without hardcoding the
    // Windows directory. The API reports a byte count, not a WCHAR count.
    DWORD bytes = 0;
    GetStandardColorSpaceProfileW(nullptr, LCS_sRGB, nullptr, &bytes);
    if (bytes == 0 || bytes % sizeof(wchar_t) != 0 ||
        bytes > 32768 * sizeof(wchar_t))
        return false;
    std::vector<wchar_t> path(bytes / sizeof(wchar_t) + 1, L'\0');
    if (!GetStandardColorSpaceProfileW(nullptr, LCS_sRGB, path.data(), &bytes) ||
        path.front() == L'\0')
        return false;

    Microsoft::WRL::ComPtr<IWICColorContext> destination;
    if (FAILED(factory.CreateColorContext(destination.GetAddressOf())) ||
        FAILED(destination->InitializeFromFilename(path.data())))
        return false;

    Microsoft::WRL::ComPtr<IWICColorTransform> candidate;
    if (FAILED(factory.CreateColorTransformer(candidate.GetAddressOf())) ||
        FAILED(candidate->Initialize(&frame, source, destination.Get(),
                                     GUID_WICPixelFormat32bppBGRA)))
        return false;

    transform = std::move(candidate);
    return true;
}

// GIF uses a logical canvas and frame-local subrectangles. The transparent
// canvas exposes the viewer's background instead of inventing opaque pixels.
bool ReadGifUnsigned(IWICMetadataQueryReader& reader, const wchar_t* name, UINT& result) noexcept
{
    PROPVARIANT value{};
    const HRESULT hr = reader.GetMetadataByName(name, &value);
    const bool valid = SUCCEEDED(hr) &&
                       (value.vt == VT_UI1 || value.vt == VT_UI2 || value.vt == VT_UI4);
    if (valid)
        result = value.vt == VT_UI1 ? value.bVal :
                 value.vt == VT_UI2 ? value.uiVal : value.ulVal;
    PropVariantClear(&value);
    return valid;
}

struct GifCanvasCursor
{
    DecodedImage canvas;
    UINT nextIndex = 0;
};

HRESULT DecodeGifCanvas(IWICImagingFactory& factory, IWICBitmapDecoder& decoder,
                        UINT target, std::uint64_t maxPixels, DecodedImage& output,
                        ThumbnailCancel cancel, void* context, UINT* delayMs,
                        GifCanvasCursor* cursor = nullptr, bool describe = true)
{
    using Microsoft::WRL::ComPtr;
    constexpr HRESULT cancellation = HRESULT_FROM_WIN32(ERROR_CANCELLED);
    const auto cancelled = [&](UINT rows = 0) noexcept {
        return cancel && cancel(context, rows);
    };
    if (cancelled())
        return cancellation;

    ComPtr<IWICMetadataQueryReader> screen;
    HRESULT hr = decoder.GetMetadataQueryReader(screen.GetAddressOf());
    if (FAILED(hr))
        return hr;
    UINT width = 0, height = 0;
    if (!ReadGifUnsigned(*screen.Get(), L"/logscrdesc/Width", width) ||
        !ReadGifUnsigned(*screen.Get(), L"/logscrdesc/Height", height) ||
        width == 0 || height == 0 || width > 65535 || height > 65535)
        return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);

    const auto pixels = static_cast<std::uint64_t>(width) * height;
    if (pixels > maxPixels || pixels > kMaximumDecodedBytes / kBytesPerPixel)
        return HRESULT_FROM_WIN32(ERROR_FILE_TOO_LARGE);

    // Reconstruct arbitrary target frames from their prefix, with a bound on
    // both frame count and total pixel work for untrusted input.
    constexpr UINT kMaximumPrefixFrames = 4096;
    constexpr auto kMaximumPrefixPixels = (kMaximumDecodedBytes / kBytesPerPixel) * 16;
    const bool sequential = cursor && target != 0 && cursor->nextIndex == target &&
                            cursor->canvas.width == width && cursor->canvas.height == height;
    const UINT first = sequential ? target : 0;
    if (target - first >= kMaximumPrefixFrames)
        return HRESULT_FROM_WIN32(ERROR_FILE_TOO_LARGE);
    std::uint64_t processed = 0;
    DecodedImage canvas;
    if (sequential)
        canvas = cursor->canvas;
    else
    {
        canvas.width = width;
        canvas.height = height;
        canvas.stride = static_cast<UINT>(width * kBytesPerPixel);
        canvas.bgra.resize(static_cast<std::size_t>(pixels * kBytesPerPixel), 0);
    }
    DecodedImage postDisposal;
    UINT targetDelay = 0;

    for (UINT index = first; index <= target; ++index)
    {
        if (cancelled())
            return cancellation;
        ComPtr<IWICBitmapFrameDecode> frame;
        hr = decoder.GetFrame(index, frame.GetAddressOf());
        if (FAILED(hr))
            return hr;
        ComPtr<IWICMetadataQueryReader> metadata;
        hr = frame->GetMetadataQueryReader(metadata.GetAddressOf());
        if (FAILED(hr))
            return hr;
        UINT left = 0, top = 0, w = 0, h = 0;
        if (!ReadGifUnsigned(*metadata.Get(), L"/imgdesc/Left", left) ||
            !ReadGifUnsigned(*metadata.Get(), L"/imgdesc/Top", top) ||
            !ReadGifUnsigned(*metadata.Get(), L"/imgdesc/Width", w) ||
            !ReadGifUnsigned(*metadata.Get(), L"/imgdesc/Height", h) ||
            w == 0 || h == 0 || left >= width || top >= height ||
            w > width - left || h > height - top)
            return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);
        UINT decodedWidth = 0, decodedHeight = 0;
        hr = frame->GetSize(&decodedWidth, &decodedHeight);
        if (FAILED(hr))
            return hr;
        if (decodedWidth != w || decodedHeight != h)
            return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);

        const auto framePixels = static_cast<std::uint64_t>(w) * h;
        if (framePixels > kMaximumPrefixPixels - processed)
            return HRESULT_FROM_WIN32(ERROR_FILE_TOO_LARGE);
        processed += framePixels;

        UINT disposal = 0;
        ReadGifUnsigned(*metadata.Get(), L"/grctlext/Disposal", disposal);
        if (index == target)
        {
            // Preserve the prior canvas only for a displayed restore-to-
            // previous frame. Intermediate frames require no saved snapshot.
            if (cursor && disposal == 3 && !sequential)
                postDisposal = canvas;
            UINT delay = 0;
            ReadGifUnsigned(*metadata.Get(), L"/grctlext/Delay", delay);
            // Metadata is in hundredths of a second; zero/missing delay
            // receives a bounded default instead of a busy animation loop.
            targetDelay = delay == 0 || delay > 65535 ? 100 : delay * 10;
            canvas.sourceColors = DescribeSourceColors(factory, *frame.Get());
            if (describe)
                canvas.source = DescribeImageSource(decoder, *frame.Get());
        }

        if (cancelled())
            return cancellation;
        ComPtr<IWICFormatConverter> converter;
        hr = factory.CreateFormatConverter(converter.GetAddressOf());
        if (FAILED(hr))
            return hr;
        hr = converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppBGRA,
                                   WICBitmapDitherTypeNone, nullptr, 0.0,
                                   WICBitmapPaletteTypeCustom);
        if (FAILED(hr))
            return hr;
        if (cancelled())
            return cancellation;

        const UINT stride = static_cast<UINT>(w * kBytesPerPixel);
        constexpr UINT kRowsPerStrip = 16;
        std::vector<std::uint8_t> strip(static_cast<std::size_t>(stride) *
                                        (std::min)(h, kRowsPerStrip));
        for (UINT start = 0; start < h;)
        {
            const UINT rows = (std::min)(h - start, kRowsPerStrip);
            WICRect rect{0, static_cast<INT>(start), static_cast<INT>(w), static_cast<INT>(rows)};
            hr = converter->CopyPixels(&rect, stride, stride * rows, strip.data());
            if (FAILED(hr))
                return hr;
            for (UINT row = 0; row < rows; ++row)
            {
                auto* destination = canvas.bgra.data() +
                    static_cast<std::size_t>(top + start + row) * canvas.stride +
                    static_cast<std::size_t>(left) * kBytesPerPixel;
                const auto* source = strip.data() + static_cast<std::size_t>(row) * stride;

                // For an intermediate frame, only its post-disposal state
                // matters. Restore-to-previous (3) is a no-op on the prior
                // canvas; restore-to-background (2) clears its rectangle.
                // Still decode every strip to detect corrupt intermediate data.
                if (index != target && disposal == 3)
                    continue;
                if (index != target && disposal == 2)
                {
                    std::fill_n(destination, stride, std::uint8_t{0});
                    continue;
                }

                for (UINT col = 0; col < w; ++col)
                {
                    const auto offset = static_cast<std::size_t>(col) * kBytesPerPixel;
                    if (source[offset + 3] != 0)
                        std::copy_n(source + offset, 4, destination + offset);
                }
            }
            start += rows;
            if (index == target && cancelled(start))
                return cancellation;
        }

        if (cursor && index == target)
        {
            if (disposal != 3)
            {
                postDisposal = canvas;
                if (disposal == 2)
                {
                    for (UINT row = 0; row < h; ++row)
                    {
                        auto* destination = postDisposal.bgra.data() +
                            static_cast<std::size_t>(top + row) * postDisposal.stride +
                            static_cast<std::size_t>(left) * kBytesPerPixel;
                        std::fill_n(destination, stride, std::uint8_t{0});
                    }
                }
            }
            // Publish only after all fallible decoding and allocations.
            // For a sequential restore-to-previous the retained canvas is
            // already exactly the required post-disposal state.
            if (disposal != 3 || !sequential)
                cursor->canvas = std::move(postDisposal);
            cursor->nextIndex = target + 1;
        }
    }

    output = std::move(canvas);
    if (delayMs)
        *delayMs = targetDelay;
    return S_OK;
}

HRESULT Decode(const wchar_t* path, UINT frameIndex, DecodedImage& image, UINT* frameCount,
               std::uint64_t maxPixels, bool preferEmbedded, bool* embedded,
               ThumbnailCancel cancel, void* context, bool autoRotate, UINT* frameDelayMs)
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
    GUID container{};
    if (!thumbnail && SUCCEEDED(decoder->GetContainerFormat(&container)) &&
        container == GUID_ContainerFormatGif)
    {
        hr = DecodeGifCanvas(*factory.Get(), *decoder.Get(), frameIndex, maxPixels,
                             image, cancel, context, count > 1 ? frameDelayMs : nullptr,
                             nullptr, !embedded);
        if (SUCCEEDED(hr))
        {
            if (!embedded)
                ObserveFileSize(path, image.source);
            if (frameCount)
                *frameCount = count;
        }
        return hr;
    }
    IWICBitmapSource* source = thumbnail ? thumbnail.Get() : frame.Get();

    UINT width = 0;
    UINT height = 0;
    hr = source->GetSize(&width, &height);
    if (FAILED(hr))
        return hr;
    if (width == 0 || height == 0)
        return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);

    const std::uint64_t pixels = static_cast<std::uint64_t>(width) * height;
    if (pixels > maxPixels || pixels > kMaximumDecodedBytes / kBytesPerPixel)
        return HRESULT_FROM_WIN32(ERROR_FILE_TOO_LARGE);

    if (cancelled())
        return cancellation;
    Microsoft::WRL::ComPtr<IWICColorTransform> colorTransform;
    Microsoft::WRL::ComPtr<IWICFormatConverter> converter;
    IWICBitmapSource* decodedSource = nullptr;
    // Transform the original format directly (e.g. CMYK must not be
    // converted to RGB before applying its source ICC profile).
    if (!thumbnail && TryCreateColorTransform(*factory.Get(), *frame.Get(), colorTransform))
        decodedSource = colorTransform.Get();
    else
    {
        if (cancelled())
            return cancellation;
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
        decodedSource = converter.Get();
    }
    if (cancelled())
        return cancellation;

    Microsoft::WRL::ComPtr<IWICBitmapFlipRotator> rotated;
    bool swapResolution = false;
    if (autoRotate)
    {
        const auto orientation = GetExifOrientation(*decoder.Get(), *frame.Get(), width, height);
        if (orientation != WICBitmapTransformRotate0)
        {
            hr = factory->CreateBitmapFlipRotator(rotated.GetAddressOf());
            if (FAILED(hr))
                return hr;
            const auto quarterTurns = static_cast<unsigned>(orientation) & 3U;
            swapResolution = quarterTurns == 1 || quarterTurns == 3;
            hr = rotated->Initialize(decodedSource, orientation);
            if (FAILED(hr))
                return hr;
            // Orthogonal transforms preserve the validated pixel count.
            hr = rotated->GetSize(&width, &height);
            if (FAILED(hr))
                return hr;
            if (static_cast<std::uint64_t>(width) * height != pixels)
                return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);
            decodedSource = rotated.Get();
        }
    }

    if (cancelled())
        return cancellation;
    // The pixel limit bounds both 32-bit CopyPixels arguments.
    static_assert(kMaximumDecodedBytes <= (std::numeric_limits<UINT>::max)());
    const auto stride = static_cast<UINT>(width * kBytesPerPixel);
    const auto bytes = static_cast<UINT>(pixels * kBytesPerPixel);
    DecodedImage decoded;
    decoded.width = width;
    decoded.height = height;
    decoded.stride = stride;
    decoded.bgra.resize(bytes);
    // Keep thumbnail cancellation semantics: no extra source metadata
    // calls are necessary for the thumbnail-only pixel consumer.
    if (!embedded)
    {
        decoded.sourceColors = DescribeSourceColors(*factory.Get(), *source);
        decoded.source = DescribeImageSource(*decoder.Get(), *frame.Get());
        if (swapResolution)
            std::swap(decoded.source.dpiX, decoded.source.dpiY);
        ObserveFileSize(path, decoded.source);
    }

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
            hr = decodedSource->CopyPixels(&rect, decoded.stride,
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
        hr = decodedSource->CopyPixels(nullptr, decoded.stride, bytes, decoded.bgra.data());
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

struct GifFrameSequence::Impl
{
    Microsoft::WRL::ComPtr<IWICImagingFactory> factory;
    Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
    UINT count = 0;
    ImageSourceDescription fileInfo;
    GifCanvasCursor cursor;
};

GifFrameSequence::GifFrameSequence() noexcept = default;
GifFrameSequence::~GifFrameSequence() = default;

void GifFrameSequence::Reset() noexcept
{
    impl_.reset();
}

bool GifFrameSequence::IsOpen() const noexcept
{
    return impl_ != nullptr;
}

HRESULT GifFrameSequence::Open(const wchar_t* path) noexcept
{
    Reset();
    if (!path || !*path)
        return E_INVALIDARG;
    try
    {
        auto candidate = std::make_unique<Impl>();
        HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr,
                                      CLSCTX_INPROC_SERVER,
                                      IID_PPV_ARGS(candidate->factory.GetAddressOf()));
        if (FAILED(hr))
            return hr;
        hr = candidate->factory->CreateDecoderFromFilename(
            path, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand,
            candidate->decoder.GetAddressOf());
        if (FAILED(hr))
            return hr;
        GUID format{};
        hr = candidate->decoder->GetContainerFormat(&format);
        if (FAILED(hr))
            return hr;
        if (format != GUID_ContainerFormatGif)
            return S_FALSE;
        hr = candidate->decoder->GetFrameCount(&candidate->count);
        if (FAILED(hr))
            return hr;
        if (candidate->count < 2)
            return S_FALSE;
        ObserveFileSize(path, candidate->fileInfo);
        impl_ = std::move(candidate);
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

HRESULT GifFrameSequence::ReadFrame(UINT index, DecodedImage& output,
                                    UINT& count, UINT& delayMs) noexcept
{
    output = {};
    count = 0;
    delayMs = 0;
    if (!impl_ || index >= impl_->count)
        return E_INVALIDARG;
    try
    {
        const HRESULT hr = DecodeGifCanvas(*impl_->factory.Get(), *impl_->decoder.Get(),
            index, (std::numeric_limits<std::uint64_t>::max)(), output,
            nullptr, nullptr, &delayMs, &impl_->cursor);
        if (SUCCEEDED(hr))
        {
            count = impl_->count;
            output.source.fileBytes = impl_->fileInfo.fileBytes;
            output.source.fileSizeKnown = impl_->fileInfo.fileSizeKnown;
        }
        return hr;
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

HRESULT DecodeFrame(const wchar_t* path, UINT frameIndex, DecodedImage& output,
                    UINT* frameCount, bool autoRotate, UINT* frameDelayMs) noexcept
{
    output = {};
    if (frameCount)
        *frameCount = 0;
    if (frameDelayMs)
        *frameDelayMs = 0;
    if (path == nullptr || *path == L'\0')
        return E_INVALIDARG;

    try
    {
        return Decode(path, frameIndex, output, frameCount,
                      (std::numeric_limits<std::uint64_t>::max)(), false, nullptr,
                      nullptr, nullptr, autoRotate, frameDelayMs);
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
                      cancel, context, false, nullptr);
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

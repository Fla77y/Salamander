// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
// Native Windows acceptance for the replacement PictView image decoder.

#include "../../src/plugins/pictview/WicImageDecoder.h"

#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdint>
#include <string>
#include <vector>

namespace
{
constexpr std::array<unsigned char, 62> kTwoPixelBmp = {
    0x42, 0x4D, 62, 0, 0, 0, 0, 0, 0, 0, 54, 0, 0, 0, // BITMAPFILEHEADER
    40, 0, 0, 0, 2, 0, 0, 0, 1, 0, 0, 0, 1, 0, 24, 0, // BITMAPINFOHEADER
    0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 255, 0, 255, 0, 0, 0 // red and green BGR; 2-byte row padding
};
static_assert(kTwoPixelBmp.size() == 62, "invalid BMP fixture");

// A complete 1x1 RGBA PNG: R=0x80, G=0x40, B=0x20, A=0x7f.
// This catches accidental conversion to premultiplied BGRA.
constexpr std::array<unsigned char, 70> kAlphaPng = {
    0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A,
    0x00, 0x00, 0x00, 0x0D, 0x49, 0x48, 0x44, 0x52,
    0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01,
    0x08, 0x06, 0x00, 0x00, 0x00, 0x1F, 0x15, 0xC4,
    0x89, 0x00, 0x00, 0x00, 0x0D, 0x49, 0x44, 0x41,
    0x54, 0x78, 0x9C, 0x63, 0x68, 0x70, 0x50, 0xA8,
    0x07, 0x00, 0x03, 0x84, 0x01, 0x60, 0xAC, 0x37,
    0x4B, 0x3A, 0x00, 0x00, 0x00, 0x00, 0x49, 0x45,
    0x4E, 0x44, 0xAE, 0x42, 0x60, 0x82
};


// Synthetic 8x8 red JPEG with an independent 2x2 green EXIF IFD1 JPEG
// thumbnail, generated from solid-color pixels. Lossy JPEG channels are
// checked with tolerance; the two images are intentionally distinguishable.
constexpr std::array<unsigned char, 653> kEmbeddedPreviewJpeg = {
    0xFF, 0xD8, 0xFF, 0xE1, 0x01, 0x6B, 0x45, 0x78, 0x69, 0x66, 0x00, 0x00,
    0x49, 0x49, 0x2A, 0x00, 0x08, 0x00, 0x00, 0x00, 0x01, 0x00, 0x12, 0x01,
    0x03, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x1A, 0x00,
    0x00, 0x00, 0x03, 0x00, 0x03, 0x01, 0x03, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x06, 0x00, 0x00, 0x00, 0x01, 0x02, 0x04, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x44, 0x00, 0x00, 0x00, 0x02, 0x02, 0x04, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x1F, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xD8, 0xFF, 0xE0,
    0x00, 0x10, 0x4A, 0x46, 0x49, 0x46, 0x00, 0x01, 0x01, 0x00, 0x00, 0x01,
    0x00, 0x01, 0x00, 0x00, 0xFF, 0xDB, 0x00, 0x43, 0x00, 0x02, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x02, 0x01, 0x01, 0x01, 0x02, 0x02, 0x02, 0x02, 0x02,
    0x04, 0x03, 0x02, 0x02, 0x02, 0x02, 0x05, 0x04, 0x04, 0x03, 0x04, 0x06,
    0x05, 0x06, 0x06, 0x06, 0x05, 0x06, 0x06, 0x06, 0x07, 0x09, 0x08, 0x06,
    0x07, 0x09, 0x07, 0x06, 0x06, 0x08, 0x0B, 0x08, 0x09, 0x0A, 0x0A, 0x0A,
    0x0A, 0x0A, 0x06, 0x08, 0x0B, 0x0C, 0x0B, 0x0A, 0x0C, 0x09, 0x0A, 0x0A,
    0x0A, 0xFF, 0xDB, 0x00, 0x43, 0x01, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02,
    0x05, 0x03, 0x03, 0x05, 0x0A, 0x07, 0x06, 0x07, 0x0A, 0x0A, 0x0A, 0x0A,
    0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A,
    0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A,
    0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A,
    0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0xFF, 0xC0,
    0x00, 0x11, 0x08, 0x00, 0x02, 0x00, 0x02, 0x03, 0x01, 0x22, 0x00, 0x02,
    0x11, 0x01, 0x03, 0x11, 0x01, 0xFF, 0xC4, 0x00, 0x15, 0x00, 0x01, 0x01,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x07, 0xFF, 0xC4, 0x00, 0x14, 0x10, 0x01, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0xFF, 0xC4, 0x00, 0x14, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x09,
    0xFF, 0xC4, 0x00, 0x14, 0x11, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xDA,
    0x00, 0x0C, 0x03, 0x01, 0x00, 0x02, 0x11, 0x03, 0x11, 0x00, 0x3F, 0x00,
    0xAC, 0x00, 0x2B, 0xC2, 0x9B, 0xFF, 0xD9, 0xFF, 0xE0, 0x00, 0x10, 0x4A,
    0x46, 0x49, 0x46, 0x00, 0x01, 0x01, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00,
    0x00, 0xFF, 0xDB, 0x00, 0x43, 0x00, 0x02, 0x01, 0x01, 0x01, 0x01, 0x01,
    0x02, 0x01, 0x01, 0x01, 0x02, 0x02, 0x02, 0x02, 0x02, 0x04, 0x03, 0x02,
    0x02, 0x02, 0x02, 0x05, 0x04, 0x04, 0x03, 0x04, 0x06, 0x05, 0x06, 0x06,
    0x06, 0x05, 0x06, 0x06, 0x06, 0x07, 0x09, 0x08, 0x06, 0x07, 0x09, 0x07,
    0x06, 0x06, 0x08, 0x0B, 0x08, 0x09, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x06,
    0x08, 0x0B, 0x0C, 0x0B, 0x0A, 0x0C, 0x09, 0x0A, 0x0A, 0x0A, 0xFF, 0xDB,
    0x00, 0x43, 0x01, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x05, 0x03, 0x03,
    0x05, 0x0A, 0x07, 0x06, 0x07, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A,
    0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A,
    0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A,
    0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A,
    0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0xFF, 0xC0, 0x00, 0x11, 0x08,
    0x00, 0x08, 0x00, 0x08, 0x03, 0x01, 0x22, 0x00, 0x02, 0x11, 0x01, 0x03,
    0x11, 0x01, 0xFF, 0xC4, 0x00, 0x15, 0x00, 0x01, 0x01, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x08, 0xFF, 0xC4, 0x00, 0x14, 0x10, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF,
    0xC4, 0x00, 0x15, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x09, 0xFF, 0xC4,
    0x00, 0x14, 0x11, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xDA, 0x00, 0x0C,
    0x03, 0x01, 0x00, 0x02, 0x11, 0x03, 0x11, 0x00, 0x3F, 0x00, 0x8B, 0xC0,
    0x14, 0xD7, 0xF1, 0xFF, 0xD9,
};

bool Check(bool condition, const char* scenario)
{
    if (!condition)
        std::fprintf(stderr, "FAIL: %s\n", scenario);
    return condition;
}

bool WriteBytes(const std::wstring& path, const unsigned char* data, DWORD size)
{
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;

    DWORD written = 0;
    const bool success = WriteFile(file, data, size, &written, nullptr) != FALSE &&
                         written == size;
    CloseHandle(file);
    return success;
}

// Generate uncompressed BMPs on either side of the legacy binary-megapixel
// threshold without relying on the production decoder to construct them.
bool WriteLimitBmp(const std::wstring& path, DWORD width, DWORD height, bool rowPattern = false)
{
    const DWORD stride = (width * 3 + 3) & ~3UL;
    const DWORD pixelBytes = stride * height;
    std::vector<unsigned char> bytes(54 + pixelBytes, 0);
    std::copy_n(kTwoPixelBmp.begin(), 54, bytes.begin());
    const auto setDword = [&](std::size_t offset, DWORD value) {
        for (unsigned int i = 0; i != 4; ++i)
            bytes[offset + i] = static_cast<unsigned char>(value >> (8 * i));
    };
    setDword(2, static_cast<DWORD>(bytes.size()));
    setDword(18, width);
    setDword(22, height);
    setDword(34, pixelBytes);
    if (rowPattern)
    {
        // BMP stores bottom-up rows. Encode the independent expected
        // top-down row number in red and the column number in green.
        for (DWORD row = 0; row < height; ++row)
            for (DWORD col = 0; col < width; ++col)
            {
                const auto offset = 54 + (height - 1 - row) * stride + col * 3;
                bytes[offset + 1] = static_cast<unsigned char>(col);
                bytes[offset + 2] = static_cast<unsigned char>(row);
            }
    }
    return WriteBytes(path, bytes.data(), static_cast<DWORD>(bytes.size()));
}

bool TestThumbnailPolicy(const std::wstring& folder)
{
    const auto jpeg = folder + L"\\thumbnail-preview.jpg";
    const auto bmp = folder + L"\\thumbnail-limit.bmp";
    using pictview::wic::DecodeThumbnail;
    pictview::wic::DecodedImage result;
    bool embedded = false;
    bool ok = Check(WriteBytes(jpeg, kEmbeddedPreviewJpeg.data(),
                              static_cast<DWORD>(kEmbeddedPreviewJpeg.size())),
                    "JPEG with independently colored EXIF preview created");
    if (ok)
    {
        const auto hr = DecodeThumbnail(jpeg.c_str(), 1, true, result, embedded);
        ok = Check(SUCCEEDED(hr) && embedded && result.width == 2 &&
                   result.height == 2 && result.bgra.size() == 16 &&
                   result.bgra[0] < 16 && result.bgra[1] > 239 && result.bgra[2] < 16,
                   "fast pass selects embedded green JPEG preview");
        const auto full = DecodeThumbnail(jpeg.c_str(), 1, false, result, embedded);
        ok &= Check(SUCCEEDED(full) && !embedded && result.width == 8 &&
                    result.height == 8 && result.bgra.size() == 256 &&
                    result.bgra[0] < 16 && result.bgra[1] < 16 && result.bgra[2] > 239,
                    "quality pass or ignore-preview policy selects red full image");
    }
    if (Check(WriteLimitBmp(bmp, 1024, 1024), "exact megapixel fixture created"))
    {
        const auto hr = DecodeThumbnail(bmp.c_str(), 1, true, result, embedded);
        ok &= Check(SUCCEEDED(hr) && !embedded && result.width == 1024 &&
                    result.height == 1024 && result.bgra.size() == 4194304,
                    "no embedded preview: full frame at limit accepted");
        const auto zero = DecodeThumbnail(bmp.c_str(), 0, true, result, embedded);
        ok &= Check(zero == HRESULT_FROM_WIN32(ERROR_FILE_TOO_LARGE) &&
                    !embedded && result.width == 0 && result.bgra.empty(),
                    "zero thumbnail limit rejects without retaining pixels");
    }
    else
        ok = false;

    if (Check(WriteLimitBmp(bmp, 1025, 1024), "over-limit fixture created"))
    {
        const auto hr = DecodeThumbnail(bmp.c_str(), 1, false, result, embedded);
        ok &= Check(hr == HRESULT_FROM_WIN32(ERROR_FILE_TOO_LARGE) &&
                    !embedded && result.width == 0 && result.bgra.empty(),
                    "over-limit image refused before returning any pixels");
        const auto viewer = pictview::wic::DecodeFirstFrame(bmp.c_str(), result);
        ok &= Check(SUCCEEDED(viewer) && result.width == 1025 &&
                    result.height == 1024,
                    "thumbnail preference does not constrain ordinary viewer");
    }
    else
        ok = false;

    DeleteFileW(jpeg.c_str());
    DeleteFileW(bmp.c_str());
    if (ok)
        std::puts("PASS: WIC thumbnail preview preference, fallback and megapixel limit");
    return ok;
}

// Deterministic cancellation during actual CopyPixels, without sleeps,
// worker timing assumptions, or changing the source file.
struct ThumbnailCancellationProbe
{
    UINT cancelAt;
    UINT lastRow = 0;
    UINT nonzeroCalls = 0;
    bool increasing = true;
};

bool CancelThumbnail(void* context, UINT rows) noexcept
{
    auto& probe = *static_cast<ThumbnailCancellationProbe*>(context);
    if (rows != 0)
    {
        probe.increasing &= rows > probe.lastRow;
        probe.lastRow = rows;
        ++probe.nonzeroCalls;
    }
    return rows >= probe.cancelAt;
}

bool TestThumbnailCancellation(const std::wstring& folder)
{
    using pictview::wic::DecodeThumbnail;
    const auto path = folder + L"\\thumbnail-cancel.bmp";
    if (!Check(WriteLimitBmp(path, 5, 37, true), "patterned thumbnail cancellation fixture"))
        return false;
    pictview::wic::DecodedImage result;
    bool embedded = false;
    const HRESULT cancelled = HRESULT_FROM_WIN32(ERROR_CANCELLED);
    ThumbnailCancellationProbe completed{38};
    const auto hr = DecodeThumbnail(path.c_str(), 1, false, result, embedded,
                                    CancelThumbnail, &completed);
    bool ok = Check(SUCCEEDED(hr) && !embedded && result.width == 5 &&
                    result.height == 37 && result.stride == 20 &&
                    result.bgra.size() == 740 && completed.increasing &&
                    completed.lastRow == 37 && completed.nonzeroCalls >= 2,
                    "chunked decode completes with multiple increasing progress checkpoints");
    if (ok)
    {
        for (UINT row = 0; row < 37; ++row)
            for (UINT col = 0; col < 5; ++col)
            {
                const auto* pixel = result.bgra.data() + row * 20 + col * 4;
                ok &= Check(pixel[0] == 0 && pixel[1] == col &&
                            pixel[2] == row && pixel[3] == 255,
                            "chunked decode preserves exact top-down BGRA row order");
            }
    }

    ThumbnailCancellationProbe during{1};
    const auto mid = DecodeThumbnail(path.c_str(), 1, false, result, embedded,
                                     CancelThumbnail, &during);
    ok &= Check(mid == cancelled && during.lastRow > 0 && during.lastRow < 37 &&
                during.nonzeroCalls == 1 && !embedded && result.width == 0 &&
                result.height == 0 && result.bgra.empty(),
                "cancel during pixel decoding stops before final row and clears output");

    ThumbnailCancellationProbe last{37};
    const auto final = DecodeThumbnail(path.c_str(), 1, false, result, embedded,
                                       CancelThumbnail, &last);
    ok &= Check(final == cancelled && last.lastRow == 37 && result.bgra.empty() &&
                !embedded && result.width == 0,
                "cancel at final strip prevents publication");

    ThumbnailCancellationProbe early{0};
    const auto before = DecodeThumbnail((folder + L"\\absent-cancel.bmp").c_str(),
                                        1, false, result, embedded, CancelThumbnail, &early);
    ok &= Check(before == cancelled && early.nonzeroCalls == 0 &&
                result.bgra.empty() && !embedded,
                "cancel before opening prevents file access");

    ThumbnailCancellationProbe again{38};
    const auto retry = DecodeThumbnail(path.c_str(), 1, false, result, embedded,
                                       CancelThumbnail, &again);
    ok &= Check(SUCCEEDED(retry) && result.bgra.size() == 740 &&
                again.lastRow == 37 && !embedded,
                "fresh decode after cancellation still succeeds");
    DeleteFileW(path.c_str());
    if (ok)
        std::puts("PASS: WIC thumbnail cooperative cancellation and exact strip pixels");
    return ok;
}

// Create an actual two-page TIFF via the Windows encoder for frame-navigation
// regression. No checked-in binaries or external codecs are required.
bool WriteTwoFrameTiff(const std::wstring& path)
{
    using Microsoft::WRL::ComPtr;
    ComPtr<IWICImagingFactory> factory;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr,
                                   CLSCTX_INPROC_SERVER,
                                   IID_PPV_ARGS(factory.GetAddressOf()));
    if (FAILED(hr))
        return false;
    ComPtr<IWICStream> stream;
    hr = factory->CreateStream(stream.GetAddressOf());
    if (FAILED(hr))
        return false;
    hr = stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE);
    if (FAILED(hr))
        return false;
    ComPtr<IWICBitmapEncoder> encoder;
    hr = factory->CreateEncoder(GUID_ContainerFormatTiff, nullptr,
                                encoder.GetAddressOf());
    if (FAILED(hr))
        return false;
    hr = encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache);
    if (FAILED(hr))
        return false;

    for (int frame = 0; frame != 2; ++frame)
    {
        ComPtr<IWICBitmapFrameEncode> page;
        ComPtr<IPropertyBag2> properties;
        hr = encoder->CreateNewFrame(page.GetAddressOf(),
                                     properties.GetAddressOf());
        if (FAILED(hr))
            return false;
        hr = page->Initialize(properties.Get());
        if (FAILED(hr))
            return false;
        hr = page->SetSize(1, 1);
        if (FAILED(hr))
            return false;
        WICPixelFormatGUID pixelFormat = GUID_WICPixelFormat24bppBGR;
        hr = page->SetPixelFormat(&pixelFormat);
        if (FAILED(hr) || pixelFormat != GUID_WICPixelFormat24bppBGR)
            return false;
        BYTE pixel[4] = {0, static_cast<BYTE>(frame == 0 ? 0 : 255),
                               static_cast<BYTE>(frame == 0 ? 255 : 0), 0};
        hr = page->WritePixels(1, 4, 4, pixel);
        if (FAILED(hr) || FAILED(page->Commit()))
            return false;
    }
    return SUCCEEDED(encoder->Commit());
}

bool WriteOrientationImage(const std::wstring& path, const GUID& container, USHORT orientation,
                           UINT exifWidth = 0, UINT exifHeight = 0)
{
    using Microsoft::WRL::ComPtr;
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(factory.GetAddressOf()))) ||
        FAILED(factory->CreateStream(stream.GetAddressOf())) ||
        FAILED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) ||
        FAILED(factory->CreateEncoder(container, nullptr, encoder.GetAddressOf())) ||
        FAILED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache)) ||
        FAILED(encoder->CreateNewFrame(frame.GetAddressOf(), nullptr)) ||
        FAILED(frame->Initialize(nullptr)) || FAILED(frame->SetSize(32, 16)))
        return false;

    WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;
    ComPtr<IWICMetadataQueryWriter> metadata;
    PROPVARIANT value{};
    value.vt = VT_UI2;
    value.uiVal = orientation;
    const wchar_t* orientationTag = container == GUID_ContainerFormatJpeg
        ? L"/app1/ifd/{ushort=274}" : L"/ifd/{ushort=274}";
    if (FAILED(frame->SetPixelFormat(&format)) || format != GUID_WICPixelFormat24bppBGR ||
        FAILED(frame->GetMetadataQueryWriter(metadata.GetAddressOf())) ||
        FAILED(metadata->SetMetadataByName(orientationTag, &value)))
        return false;
    if (exifWidth && exifHeight)
    {
        value.vt = VT_UI4;
        value.ulVal = exifWidth;
        if (FAILED(metadata->SetMetadataByName(L"/app1/ifd/exif/{ushort=40962}", &value)))
            return false;
        value.ulVal = exifHeight;
        if (FAILED(metadata->SetMetadataByName(L"/app1/ifd/exif/{ushort=40963}", &value)))
            return false;
    }

    // Four solid quadrants avoid compression noise at the sample points.
    constexpr BYTE colors[4][3] = {{0, 0, 255}, {0, 255, 0}, {255, 0, 0}, {0, 255, 255}};
    BYTE pixels[32 * 16 * 3];
    for (UINT y = 0; y < 16; ++y)
        for (UINT x = 0; x < 32; ++x)
            std::copy_n(colors[(y >= 8 ? 2 : 0) + (x >= 16 ? 1 : 0)], 3,
                        pixels + (y * 32 + x) * 3);
    return SUCCEEDED(frame->WritePixels(16, 32 * 3, sizeof(pixels), pixels)) &&
           SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}

bool TestJpegOrientation(const std::wstring& folder)
{
    using namespace pictview::wic;
    // Output corner -> input corner. Positions are UL, UR, LL, LR.
    constexpr UINT corners[9][4] = {{0, 1, 2, 3}, {1, 0, 3, 2}, {3, 2, 1, 0}, {2, 3, 0, 1},
                                     {0, 2, 1, 3}, {2, 0, 3, 1}, {3, 1, 2, 0}, {1, 3, 0, 2}, {0, 1, 2, 3}};
    const auto sample = [](const DecodedImage& image, UINT corner) {
        const UINT x = image.width * ((corner & 1) ? 3 : 1) / 4;
        const UINT y = image.height * ((corner & 2) ? 3 : 1) / 4;
        return image.bgra.data() + y * image.stride + x * 4;
    };
    bool ok = true;
    for (USHORT orientation = 1; orientation <= 9; ++orientation)
    {
        const auto path = folder + L"\\oriented-" + std::to_wstring(orientation) + L".jpg";
        DecodedImage raw, oriented;
        const bool swapped = orientation >= 5 && orientation <= 8;
        bool matches = Check(WriteOrientationImage(path, GUID_ContainerFormatJpeg, orientation),
                             "JPEG with EXIF orientation fixture") &&
            SUCCEEDED(DecodeFrame(path.c_str(), 0, raw, nullptr, false)) && raw.width == 32 && raw.height == 16 &&
            SUCCEEDED(DecodeFrame(path.c_str(), 0, oriented, nullptr, true)) &&
            oriented.width == (swapped ? 16U : 32U) && oriented.height == (swapped ? 32U : 16U);
        if (matches)
        {
            for (UINT corner = 0; corner < 4; ++corner)
            {
                const auto* expected = sample(raw, corners[orientation - 1][corner]);
                const auto* actual = sample(oriented, corner);
                for (int channel = 0; channel < 3; ++channel)
                    matches &= actual[channel] + 8 >= expected[channel] && expected[channel] + 8 >= actual[channel];
            }
        }
        if (!matches)
            std::printf("FAIL: JPEG orientation %u or disabled policy did not preserve the expected geometry and pixels\n",
                        static_cast<unsigned>(orientation));
        ok &= matches;
        DeleteFileW(path.c_str());
    }
    const auto stalePath = folder + L"\\stale-orientation.jpg";
    DecodedImage raw, stale;
    ok &= Check(WriteOrientationImage(stalePath, GUID_ContainerFormatJpeg, 6, 48, 16) &&
                SUCCEEDED(DecodeFrame(stalePath.c_str(), 0, raw, nullptr, false)) &&
                SUCCEEDED(DecodeFrame(stalePath.c_str(), 0, stale, nullptr, true)) &&
                stale.width == raw.width && stale.height == raw.height && stale.bgra == raw.bgra,
                "JPEG with stale EXIF dimensions is not rotated");
    DeleteFileW(stalePath.c_str());
    if (ok)
        std::puts("PASS: WIC JPEG orientation 1-8, stale dimensions, unknown tag and disabled policy");
    return ok;
}

bool TestTiffOrientation(const std::wstring& folder)
{
    using namespace pictview::wic;
    const auto path = folder + L"\\oriented.tiff";
    DecodedImage raw, oriented;
    const bool ok = Check(WriteOrientationImage(path, GUID_ContainerFormatTiff, 6),
                          "TIFF with orientation fixture") &&
        Check(SUCCEEDED(DecodeFrame(path.c_str(), 0, raw, nullptr, false)) &&
              raw.width == 32 && raw.height == 16 && raw.bgra.size() >= 4 && raw.bgra[2] == 255,
              "TIFF with AutoRotate disabled preserves stored geometry and top-left red") &&
        Check(SUCCEEDED(DecodeFrame(path.c_str(), 0, oriented, nullptr, true)) &&
              oriented.width == 16 && oriented.height == 32 && oriented.bgra.size() >= 4 &&
              oriented.bgra[0] == 255 && oriented.bgra[1] == 0 && oriented.bgra[2] == 0,
              "TIFF with AutoRotate enabled moves the bottom-left blue quadrant to top-left");
    DeleteFileW(path.c_str());
    if (ok)
        std::puts("PASS: WIC TIFF orientation and disabled policy");
    return ok;
}

// Synthetic 2x1 RGBA PNG with an embedded ICC v2 linear-sRGB profile.
// Source RGBA pixels: (64,128,192,127), (0,255,32,231).
// Expected sRGB channels follow the IEC 61966-2-1 transfer function,
// independently of WIC. Allow three levels for ICC rounding; alpha is exact.
bool TestEmbeddedColorProfile(const std::wstring& folder)
{
    constexpr std::array<unsigned char, 445> png = {
        0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00, 0x00, 0x0D,
        0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01,
        0x08, 0x06, 0x00, 0x00, 0x00, 0xF4, 0x22, 0x7F, 0x8A, 0x00, 0x00, 0x01,
        0x67, 0x69, 0x43, 0x43, 0x50, 0x49, 0x43, 0x43, 0x20, 0x50, 0x72, 0x6F,
        0x66, 0x69, 0x6C, 0x65, 0x00, 0x00, 0x78, 0x9C, 0xAD, 0x91, 0x3F, 0x4B,
        0xC3, 0x40, 0x18, 0xC6, 0x9F, 0xB4, 0x6A, 0x0B, 0xB6, 0xD5, 0xC1, 0xA1,
        0x63, 0x84, 0xEA, 0xD4, 0x2E, 0xBA, 0x38, 0xB8, 0x58, 0x87, 0x2E, 0x45,
        0x4A, 0xE9, 0xA0, 0xE2, 0x60, 0x73, 0x4D, 0xDB, 0x40, 0x9A, 0x86, 0xCB,
        0x45, 0x2D, 0x5D, 0x0B, 0x2E, 0x0E, 0x05, 0x07, 0xD1, 0xC5, 0x7F, 0x5F,
        0xC0, 0x49, 0x57, 0x41, 0x57, 0x27, 0x41, 0x11, 0xC4, 0x0F, 0xE0, 0x24,
        0x88, 0x2E, 0x52, 0xE2, 0x7B, 0x8D, 0x92, 0x0E, 0x76, 0xF3, 0x19, 0xEE,
        0xFD, 0xF1, 0xDC, 0xDD, 0x7B, 0x0F, 0xEF, 0x01, 0xA1, 0x4D, 0x93, 0x35,
        0x9C, 0xD0, 0x24, 0xD0, 0xB0, 0x04, 0x2F, 0xE6, 0xB2, 0xEA, 0xEA, 0xDA,
        0xBA, 0x1A, 0x79, 0x45, 0x0C, 0x51, 0x24, 0x10, 0xC6, 0x58, 0x99, 0x39,
        0xF6, 0x52, 0xA1, 0x90, 0xC7, 0x50, 0x7D, 0x3E, 0x40, 0x91, 0xF5, 0x3E,
        0x23, 0x7B, 0x0D, 0x3F, 0xF7, 0xA7, 0xC6, 0x2B, 0xBA, 0xC3, 0x00, 0x25,
        0x4A, 0xDC, 0x61, 0x36, 0x17, 0xC4, 0x7B, 0xC4, 0xD3, 0xDB, 0xC2, 0x96,
        0x7C, 0x41, 0x3C, 0xC5, 0xEA, 0xE5, 0x0A, 0xF1, 0x2D, 0x71, 0x9A, 0x53,
        0x40, 0xE2, 0x37, 0xE9, 0x6B, 0x7D, 0x0E, 0x8D, 0x48, 0xAE, 0xF9, 0x9C,
        0x94, 0xCC, 0x4B, 0xC5, 0x65, 0xE2, 0x34, 0x71, 0xA2, 0x36, 0xC0, 0xDA,
        0x00, 0xB3, 0x3A, 0x6F, 0x10, 0x2F, 0x12, 0xA7, 0xFC, 0x0C, 0x7D, 0xC5,
        0xE5, 0x0C, 0x34, 0xD7, 0x30, 0x45, 0xC6, 0xB0, 0x7E, 0x43, 0xC6, 0x51,
        0x44, 0x0E, 0x59, 0xA8, 0xD0, 0xE0, 0xC2, 0x80, 0x09, 0x81, 0x0C, 0x55,
        0x0B, 0xFF, 0x27, 0xA1, 0xEF, 0x08, 0x59, 0x57, 0x9A, 0x2A, 0x6B, 0xDA,
        0x2D, 0x6E, 0xD4, 0xEA, 0x22, 0xAD, 0xBA, 0x8E, 0xAE, 0x56, 0xB9, 0xAE,
        0x9B, 0x2D, 0xB9, 0x27, 0xFF, 0xC6, 0x3F, 0x1D, 0xCC, 0xDC, 0xA9, 0xCE,
        0xCF, 0xF5, 0x2D, 0x25, 0x96, 0x05, 0x46, 0x5F, 0x3C, 0xEF, 0x7D, 0x06,
        0x88, 0xEC, 0x03, 0xBD, 0xAE, 0xE7, 0x7D, 0x9D, 0x7A, 0x5E, 0xEF, 0x0C,
        0x08, 0x3F, 0x03, 0xD7, 0x56, 0x70, 0xBF, 0x79, 0x02, 0x2C, 0x7C, 0x90,
        0xDF, 0x0D, 0xBC, 0xD4, 0x31, 0x30, 0xD1, 0x01, 0x2E, 0x6F, 0x02, 0x4F,
        0x3B, 0x00, 0xAE, 0x76, 0x81, 0xE4, 0x13, 0x73, 0xF9, 0xD6, 0x4F, 0x54,
        0x45, 0x3E, 0xED, 0xCF, 0x8F, 0x14, 0x96, 0xCB, 0xF9, 0x23, 0x50, 0x6A,
        0x03, 0xF9, 0x3B, 0xE0, 0xF0, 0x08, 0x98, 0xAD, 0x52, 0xAF, 0x8D, 0x6F,
        0xBB, 0x7D, 0x63, 0x66, 0xD7, 0x7D, 0x85, 0xC8, 0x00, 0x00, 0x00, 0x11,
        0x49, 0x44, 0x41, 0x54, 0x78, 0x9C, 0x63, 0x70, 0x68, 0x38, 0x50, 0xCF,
        0xF0, 0x5F, 0xE1, 0x39, 0x00, 0x10, 0xA8, 0x04, 0x06, 0x76, 0x34, 0xE0,
        0xC2, 0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4E, 0x44, 0xAE, 0x42, 0x60,
        0x82,
    };
    const auto path = folder + L"\\linear-icc.png";
    using namespace pictview::wic;
    const auto correct = [](const DecodedImage& image) {
        if (image.width != 2 || image.height != 1 || image.stride != 8 || image.bgra.size() != 8)
            return false;
        constexpr std::array<int, 8> expected = {225, 188, 137, 127, 99, 255, 0, 231};
        for (std::size_t i = 0; i < expected.size(); ++i)
        {
            const int delta = static_cast<int>(image.bgra[i]) - expected[i];
            const int tolerance = i % 4 == 3 ? 0 : 3;
            if (delta < -tolerance || delta > tolerance)
                return false;
        }
        return true;
    };
    bool ok = Check(WriteBytes(path, png.data(), static_cast<DWORD>(png.size())),
                    "linear RGB ICC fixture created");
    if (ok)
    {
        DecodedImage viewer, thumbnail;
        bool embedded = true;
        ok = Check(SUCCEEDED(DecodeFirstFrame(path.c_str(), viewer)) && correct(viewer),
                   "embedded ICC transformed to sRGB with straight alpha");
        ok &= Check(SUCCEEDED(DecodeThumbnail(path.c_str(), 1, false, thumbnail, embedded)) &&
                    !embedded && correct(thumbnail),
                    "full-frame thumbnail uses the same embedded ICC conversion");
    }
    DeleteFileW(path.c_str());
    if (ok)
        std::puts("PASS: WIC embedded ICC color conversion and alpha");
    return ok;
}

bool Tests()
{
    wchar_t tempPath[MAX_PATH + 1] = {};
    if (!Check(GetTempPathW(MAX_PATH + 1, tempPath) > 0,
               "temporary directory available"))
        return false;

    wchar_t uniquePath[MAX_PATH + 1] = {};
    if (!Check(GetTempFileNameW(tempPath, L"pwi", 0, uniquePath) != 0,
               "unique fixture path available"))
        return false;

    const std::wstring folder(uniquePath);
    DeleteFileW(uniquePath);
    if (!Check(CreateDirectoryW(folder.c_str(), nullptr) != FALSE,
               "fixture directory created"))
        return false;

    // Arrange
    const std::wstring imagePath = folder + L"\\Grün-\u6F22\u5B57.bmp";
    const std::wstring alphaPath = folder + L"\\alpha-\u6F22\u5B57.png";
    const std::wstring corruptPath = folder + L"\\corrupt.bmp";
    const std::wstring multiPath = folder + L"\\multi-\u6F22\u5B57.tif";
    pictview::wic::DecodedImage result;

    bool ok = WriteBytes(imagePath, kTwoPixelBmp.data(),
                         static_cast<DWORD>(kTwoPixelBmp.size()));
    if (ok)
    {
        // Act
        const HRESULT hr = pictview::wic::DecodeFirstFrame(imagePath.c_str(), result);

        // Assert: output pixels must be lossless BGRA in top-down row order.
        const std::array<std::uint8_t, 8> expected =
            {0, 0, 255, 255, 0, 255, 0, 255};
        ok = Check(SUCCEEDED(hr), "WIC BMP decode succeeds with Unicode filename") &&
             Check(result.width == 2 && result.height == 1 && result.stride == 8,
                   "WIC returns correct dimensions and stride") &&
             Check(result.bgra.size() == expected.size() &&
                   std::equal(result.bgra.begin(), result.bgra.end(), expected.begin()),
                   "WIC preserves exact BGRA pixels");
    }

    if (ok)
    {
        // A one-page bitmap has exactly one frame. Out-of-range frame requests
        // must fail without preserving the previously decoded pixel buffer.
        UINT frames = 0;
        HRESULT hr = pictview::wic::DecodeFrame(imagePath.c_str(), 0, result, &frames);
        ok = Check(SUCCEEDED(hr) && frames == 1 && result.width == 2,
                   "first WIC frame and count available");
        hr = pictview::wic::DecodeFrame(imagePath.c_str(), 1, result, &frames);
        ok &= Check(FAILED(hr) && result.bgra.empty() && result.width == 0,
                    "out-of-range frame refused without stale pixels");
    }

    if (ok)
    {
        ok = Check(WriteTwoFrameTiff(multiPath), "two-frame TIFF fixture created");
        if (ok)
        {
            UINT frames = 0;
            HRESULT hr = pictview::wic::DecodeFrame(multiPath.c_str(), 0, result, &frames);
            ok = Check(SUCCEEDED(hr) && frames == 2 && result.width == 1,
                       "first TIFF frame and count");
            if (ok)
            {
                hr = pictview::wic::DecodeFrame(multiPath.c_str(), 1, result, &frames);
                const std::array<std::uint8_t, 4> green = {0, 255, 0, 255};
                ok = Check(SUCCEEDED(hr) && frames == 2 &&
                           result.bgra.size() == green.size() &&
                           std::equal(result.bgra.begin(), result.bgra.end(), green.begin()),
                           "second TIFF frame keeps its own exact pixels");
                hr = pictview::wic::DecodeFrame(multiPath.c_str(), 1, result, &frames, true);
                ok &= Check(SUCCEEDED(hr) && frames == 2 && result.width == 1 &&
                            result.height == 1 && result.bgra.size() == green.size() &&
                            std::equal(result.bgra.begin(), result.bgra.end(), green.begin()),
                            "AutoRotate leaves the untagged second TIFF frame unchanged");
            }
        }
    }

    if (ok)
    {
        // Arrange: a PNG with partial transparency and Unicode filename.
        ok = WriteBytes(alphaPath, kAlphaPng.data(),
                        static_cast<DWORD>(kAlphaPng.size()));
        if (ok)
        {
            // Act
            const HRESULT hr = pictview::wic::DecodeFirstFrame(alphaPath.c_str(), result);

            // Assert
            const std::array<std::uint8_t, 4> expected = {0x20, 0x40, 0x80, 0x7F};
            ok = Check(SUCCEEDED(hr), "WIC PNG decode succeeds") &&
                 Check(result.width == 1 && result.height == 1 &&
                       result.stride == 4, "PNG dimensions and stride correct") &&
                 Check(result.bgra.size() == expected.size() &&
                       std::equal(result.bgra.begin(), result.bgra.end(), expected.begin()),
                       "PNG preserves straight-alpha BGRA");
        }
    }

    if (ok)
    {
        // Arrange: invalid argument must not leak the previous decoded pixels.
        // Act
        const HRESULT hr = pictview::wic::DecodeFirstFrame(nullptr, result);
        // Assert
        ok = Check(hr == E_INVALIDARG, "null filename is rejected") &&
             Check(result.bgra.empty() && result.width == 0,
                   "invalid argument leaves an empty result");
    }

    if (ok)
    {
        // Arrange / Act / Assert: missing file does not retain old pixels.
        const HRESULT hr = pictview::wic::DecodeFirstFrame(
            (folder + L"\\absent.bmp").c_str(), result);
        ok = Check(FAILED(hr), "missing image is rejected") &&
             Check(result.bgra.empty() && result.height == 0,
                   "missing file preserves empty output");
    }

    if (ok)
    {
        // Arrange / Act / Assert: corrupt data cannot become an image.
        const unsigned char junk[] = {0x42, 0x4D, 0x00, 0x00};
        if (!WriteBytes(corruptPath, junk, sizeof(junk)))
            ok = false;
        else
        {
            const HRESULT hr = pictview::wic::DecodeFirstFrame(corruptPath.c_str(), result);
            ok = Check(FAILED(hr), "truncated BMP is rejected") &&
                 Check(result.bgra.empty(), "truncated BMP has no output pixels");
        }
    }

    if (ok)
    {
        // Arrange / Act / Assert: an empty path is invalid.
        const HRESULT hr = pictview::wic::DecodeFirstFrame(L"", result);
        ok = Check(hr == E_INVALIDARG, "empty filename rejected");
    }

    ok = TestThumbnailPolicy(folder) && ok;
    ok = TestThumbnailCancellation(folder) && ok;
    ok = TestJpegOrientation(folder) && ok;
    ok = TestTiffOrientation(folder) && ok;
    ok = TestEmbeddedColorProfile(folder) && ok;

    DeleteFileW(imagePath.c_str());
    DeleteFileW(alphaPath.c_str());
    DeleteFileW(corruptPath.c_str());
    DeleteFileW(multiPath.c_str());
    RemoveDirectoryW(folder.c_str());
    return ok;
}
} // namespace

int main()
{
    // The decoding contract makes COM ownership explicit; caller initializes
    // the apartment, allowing this to be used in the existing viewer thread.
    const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (!Check(SUCCEEDED(init), "COM apartment initialized"))
        return 1;

    const bool success = Tests();
    CoUninitialize();

    if (success)
        std::puts("PASS: WIC Unicode BMP decode, BGRA pixels and fail-closed errors");
    return success ? 0 : 1;
}

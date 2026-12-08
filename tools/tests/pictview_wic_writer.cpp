// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "../../src/plugins/pictview/WicImageWriter.h"
#include "../../src/plugins/pictview/WicImageDecoder.h"

#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include <cstdint>

namespace
{
bool Check(bool condition, const char* message)
{
    if (!condition)
        std::fprintf(stderr, "FAIL: %s\n", message);
    return condition;
}

// Test-owned encoded images are small, so comparing the complete bytes
// verifies a refused Save Copy did not silently change file metadata/payload.
bool ReadSmallFile(const std::wstring& path, std::vector<std::uint8_t>& bytes)
{
    HANDLE handle = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ,
                                nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
        return false;
    LARGE_INTEGER size{};
    const bool sizeOk = GetFileSizeEx(handle, &size) != FALSE &&
                        size.QuadPart > 0 && size.QuadPart <= 1024 * 1024;
    bool readOk = false;
    if (sizeOk)
    {
        bytes.resize(static_cast<std::size_t>(size.QuadPart));
        DWORD count = 0;
        readOk = ReadFile(handle, bytes.data(), static_cast<DWORD>(bytes.size()),
                          &count, nullptr) != FALSE && count == bytes.size();
    }
    const bool closeOk = CloseHandle(handle) != FALSE;
    return sizeOk && readOk && closeOk;
}

// Read the file's metadata independently of Salamander's decoder.
bool ReadResolution(const std::wstring& path, double& x, double& y)
{
    using Microsoft::WRL::ComPtr;
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    return SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr,
                    CLSCTX_INPROC_SERVER, IID_PPV_ARGS(factory.GetAddressOf()))) &&
        SUCCEEDED(factory->CreateDecoderFromFilename(path.c_str(), nullptr,
                    GENERIC_READ, WICDecodeMetadataCacheOnLoad, decoder.GetAddressOf())) &&
        SUCCEEDED(decoder->GetFrame(0, frame.GetAddressOf())) &&
        SUCCEEDED(frame->GetResolution(&x, &y));
}

bool TestWicExportResolution(const std::wstring& directory)
{
    using namespace pictview::wic;
    const struct { const wchar_t* extension; ImageFileFormat format; } formats[] = {
        {L"png", ImageFileFormat::Png}, {L"bmp", ImageFileFormat::Bmp},
        {L"jpg", ImageFileFormat::Jpeg}, {L"tif", ImageFileFormat::Tiff}
    };
    DecodedImage source;
    source.width = 2;
    source.height = 1;
    source.stride = 8;
    source.bgra = {0, 0, 255, 255, 0, 255, 0, 255};
    source.source.dpiX = 120;
    source.source.dpiY = 300;

    bool ok = true;
    for (const auto& test : formats)
    {
        const auto path = directory + L"\\DPI-\u6771\u4eac." + test.extension;
        const HRESULT saved = SaveNewImage(path.c_str(), source, test.format);
        double x = 0, y = 0;
        // Metric-based formats quantize to integer pixels per metre.
        const bool matches = SUCCEEDED(saved) && ReadResolution(path, x, y) &&
            std::abs(x - 120.0) < 0.1 && std::abs(y - 300.0) < 0.1;
        if (!matches)
            std::fprintf(stderr, "%ls: expected 120 x 300 DPI, got %g x %g\n", test.extension, x, y);
        ok &= Check(matches, "WIC export preserves both physical resolution axes");
        if (SUCCEEDED(saved))
            ok &= Check(DeleteFileW(path.c_str()) != FALSE, "remove resolution test export");
    }

    const auto baseline = directory + L"\\dpi-unknown.png";
    const auto partial = directory + L"\\dpi-partial.png";
    source.source.dpiY = 0;
    const HRESULT partialSaved = SaveNewImage(partial.c_str(), source, ImageFileFormat::Png);
    source.source.dpiX = 0;
    const HRESULT baselineSaved = SaveNewImage(baseline.c_str(), source, ImageFileFormat::Png);
    double baselineX = 0, baselineY = 0, partialX = 0, partialY = 0;
    ok &= Check(SUCCEEDED(baselineSaved) && SUCCEEDED(partialSaved) &&
                ReadResolution(baseline, baselineX, baselineY) &&
                ReadResolution(partial, partialX, partialY) &&
                partialX == baselineX && partialY == baselineY,
                "incomplete resolution uses the existing codec default");
    if (SUCCEEDED(baselineSaved))
        ok &= Check(DeleteFileW(baseline.c_str()) != FALSE, "remove default resolution test export");
    if (SUCCEEDED(partialSaved))
        ok &= Check(DeleteFileW(partial.c_str()) != FALSE, "remove partial resolution test export");
    return ok;
}

// BMP/JPEG/TIFF must actually encode pixels, not just return a valid suffix.
// Every format must also preserve an existing destination byte-for-byte.
bool TestAdditionalWicExportFormats(const std::wstring& directory)
{
    using pictview::wic::ImageFileFormat;
    const struct
    {
        const wchar_t* extension;
        ImageFileFormat format;
    } cases[] = {
        {L"bmp", ImageFileFormat::Bmp},
        {L"jpg", ImageFileFormat::Jpeg},
        {L"tif", ImageFileFormat::Tiff}
    };

    pictview::wic::DecodedImage red;
    red.width = 2;
    red.height = 1;
    red.stride = 8;
    red.bgra = {0, 0, 255, 255, 0, 0, 255, 255};
    bool success = true;

    for (const auto& test : cases)
    {
        // Arrange
        const std::wstring path = directory + L"\\export-東京." + test.extension;
        const HRESULT saved = pictview::wic::SaveNewImage(path.c_str(), red, test.format);
        std::vector<std::uint8_t> originalBytes;
        const bool snapshot = SUCCEEDED(saved) && ReadSmallFile(path, originalBytes);
        pictview::wic::DecodedImage decoded;
        const HRESULT opened = snapshot
            ? pictview::wic::DecodeFirstFrame(path.c_str(), decoded) : E_FAIL;
        const bool decodedOk = SUCCEEDED(opened) && decoded.width == 2 &&
            decoded.height == 1 && decoded.stride == 8 &&
            decoded.bgra.size() == 8 && decoded.bgra[2] >= 190 &&
            decoded.bgra[3] == 255 && decoded.bgra[7] == 255;
        if (!Check(decodedOk, "WIC BMP/JPEG/TIFF Save Copy produces a readable opaque image"))
            success = false;

        if (snapshot)
        {
            // Act: a different source must not overwrite the existing export.
            pictview::wic::DecodedImage green = red;
            green.bgra = {0, 255, 0, 255, 0, 255, 0, 255};
            const HRESULT collision =
                pictview::wic::SaveNewImage(path.c_str(), green, test.format);
            std::vector<std::uint8_t> after;
            const bool unchanged = ReadSmallFile(path, after) && after == originalBytes;

            // Assert
            if (!Check((collision == HRESULT_FROM_WIN32(ERROR_FILE_EXISTS) ||
                        collision == HRESULT_FROM_WIN32(ERROR_ALREADY_EXISTS)) &&
                       unchanged, "WIC BMP/JPEG/TIFF export collision preserves exact bytes"))
                success = false;
        }
        else
            success = false;

        if (!DeleteFileW(path.c_str()) && GetLastError() != ERROR_FILE_NOT_FOUND)
            success = false;
    }
    return success;
}

bool Tests()
{
    wchar_t directory[MAX_PATH + 1] = {};
    DWORD n = GetTempPathW(MAX_PATH + 1, directory);
    if (!Check(n != 0 && n <= MAX_PATH, "temporary path available"))
        return false;
    wchar_t unique[MAX_PATH + 1] = {};
    if (!Check(GetTempFileNameW(directory, L"wrt", 0, unique) != 0,
               "unique export fixture directory"))
        return false;

    DeleteFileW(unique);
    if (!Check(CreateDirectoryW(unique, nullptr) != FALSE,
               "isolated export directory"))
        return false;

    const std::wstring output = std::wstring(unique) + L"\\save-漢字.png";
    pictview::wic::DecodedImage source;
    source.width = 2;
    source.height = 1;
    source.stride = 8;
    source.bgra = {0x11, 0x22, 0x33, 0x7f,
                   0x44, 0x55, 0x66, 0xff};
    bool ok = Check(SUCCEEDED(pictview::wic::SaveNewImage(
                         output.c_str(), source, pictview::wic::ImageFileFormat::Png)),
                    "save first PNG under Unicode path");

    if (ok)
    {
        pictview::wic::DecodedImage decoded;
        ok = Check(SUCCEEDED(pictview::wic::DecodeFirstFrame(output.c_str(), decoded)),
                   "read PNG written by WIC encoder") &&
             Check(decoded.width == source.width && decoded.height == source.height &&
                   decoded.bgra == source.bgra, "exact BGRA and alpha round trip");

        source.bgra[0] = 0xee;
        const HRESULT collision = pictview::wic::SaveNewImage(
            output.c_str(), source, pictview::wic::ImageFileFormat::Png);
        ok &= Check(collision == HRESULT_FROM_WIN32(ERROR_FILE_EXISTS) ||
                    collision == HRESULT_FROM_WIN32(ERROR_ALREADY_EXISTS),
                    "existing output cannot be overwritten");
        pictview::wic::DecodedImage preserved;
        ok &= Check(SUCCEEDED(pictview::wic::DecodeFirstFrame(output.c_str(), preserved)) &&
                    preserved.bgra[0] == 0x11,
                    "conflicting export preserves original bytes");
    }
    // The selected encoder and the displayed suffix must never disagree.
    std::wstring path = L"C:\\Images\\photo";
    ok &= Check(pictview::wic::PrepareExportPath(
                    path, pictview::wic::ImageFileFormat::Jpeg) &&
                path == L"C:\\Images\\photo.jpg",
                "JPEG selection appends JPEG suffix");
    path = L"C:\\Images\\photo.png";
    ok &= Check(!pictview::wic::PrepareExportPath(
                    path, pictview::wic::ImageFileFormat::Jpeg) &&
                path == L"C:\\Images\\photo.png",
                "JPEG selection refuses existing PNG suffix");
    path = L"C:\\Images.with.dot\\photo";
    ok &= Check(pictview::wic::PrepareExportPath(
                    path, pictview::wic::ImageFileFormat::Tiff) &&
                path == L"C:\\Images.with.dot\\photo.tif",
                "directory dots are not treated as file extensions");
    path = L"C:\\Images\\photo.JPEG";
    ok &= Check(pictview::wic::PrepareExportPath(
                    path, pictview::wic::ImageFileFormat::Jpeg) &&
                path == L"C:\\Images\\photo.JPEG",
                "case-insensitive matching preserves explicit suffix");

    pictview::wic::DecodedImage invalid = source;
    invalid.stride = 7;
    const std::wstring rejected = std::wstring(unique) + L"\\invalid.png";
    ok &= Check(pictview::wic::SaveNewImage(
                    rejected.c_str(), invalid, pictview::wic::ImageFileFormat::Png)
                    == E_INVALIDARG,
                "invalid stride rejected");
    ok &= Check(GetFileAttributesW(rejected.c_str()) == INVALID_FILE_ATTRIBUTES,
                "invalid export leaves no artifact");

    ok &= TestAdditionalWicExportFormats(unique);
    ok &= TestWicExportResolution(unique);

    DeleteFileW(output.c_str());
    RemoveDirectoryW(unique);
    return ok;
}
}

int main()
{
    const HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (!Check(SUCCEEDED(hr), "COM initialized"))
        return 1;
    const bool success = Tests();
    CoUninitialize();
    if (success)
        std::puts("PASS: Unicode WIC export, lossless PNG, collision refusal");
    return success ? 0 : 1;
}

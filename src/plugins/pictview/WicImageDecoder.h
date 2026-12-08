// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <windows.h>

#include <cstdint>
#include <memory>
#include <vector>

namespace pictview::wic
{
// Source-format metadata, independent of the normalized BGRA memory layout.
// A zero count/depth means unknown, not zero available colors.
struct ImageColorDescription
{
    UINT colorCount = 0;
    UINT bitsPerPixel = 0;
    bool cmyk = false;
    bool grayscale = false;
};

// Optional source information for the original properties dialog. Unknown
// fields remain empty/zero; they never affect success of pixel decoding.
// Fixed-size fields keep GIF canvas snapshots and image transformations cheap.
enum class ImageExifKind { None, Jpeg, Tiff };
struct ImageSourceDescription
{
    wchar_t format[128]{};
    wchar_t compression[64]{};
    wchar_t comment[1024]{};
    UINT dpiX = 0, dpiY = 0;
    std::uint64_t fileBytes = 0;
    bool fileSizeKnown = false;
    bool uncompressed = false;
    ImageExifKind exifKind = ImageExifKind::None;
};

// Top-down, unpremultiplied 32-bit BGRA pixels. Each row contains stride bytes.
// Ownership of the pixels belongs to the caller (no WIC/COM objects escape).
struct DecodedImage
{
    UINT width = 0;
    UINT height = 0;
    UINT stride = 0;
    std::vector<std::uint8_t> bgra;
    ImageColorDescription sourceColors;
    ImageSourceDescription source;
};

// Decode the first frame using the OS-provided Windows Imaging Component.
// The caller must have initialized COM on the calling thread.
// This is a read-only operation on the original UTF-16 file path.
// On failure, output is reset to an empty image. No exceptions escape.
// Embedded frame ICC profiles are converted to standard sRGB when supported;
// absent or unsupported profiles retain the unmanaged decode path.
// An explicit 256 MiB decoded-pixel limit prevents unbounded allocation
// from untrusted images (independent of the compressed file size).
HRESULT DecodeFirstFrame(const wchar_t* path, DecodedImage& output) noexcept;

// Thumbnail-only policy: prefer an embedded thumbnail in the fast pass,
// otherwise decode the first frame. The configured limit is in units of
// 1024*1024 pixels of the selected source, checked before pixel allocation.
// Zero disallows all images. The viewer's general decode limit is unchanged.
// embedded is true only on successful decode of an embedded thumbnail.
// The optional synchronous cancellation callback receives the number of
// successfully copied rows (zero during preparation). It must not throw.
// Cancellation returns HRESULT_FROM_WIN32(ERROR_CANCELLED), without pixels.
// Individual synchronous WIC calls cannot be interrupted by this callback.
using ThumbnailCancel = bool (*)(void* context, UINT rowsDecoded) noexcept;
HRESULT DecodeThumbnail(const wchar_t* path, DWORD maxMegapixels, bool preferEmbedded,
                        DecodedImage& output, bool& embedded,
                        ThumbnailCancel cancel = nullptr, void* context = nullptr) noexcept;

// Decode a selected frame with the same ownership, size and failure guarantees.
// 'frameCount' receives the total count on success; nullptr is accepted.
// The optional viewer policy applies stored orientation to JPEG and TIFF frames.
// GIF frames use the logical canvas, including prior subrectangles and disposal.
// For a multiframe GIF, frameDelayMs receives its delay in milliseconds (100
// for zero/missing delay); for other formats and failure it receives zero.
HRESULT DecodeFrame(const wchar_t* path, UINT frameIndex, DecodedImage& output,
                    UINT* frameCount = nullptr, bool autoRotate = false,
                    UINT* frameDelayMs = nullptr) noexcept;
// Thread-affine read-only GIF sequence. A retained decoder and the
// post-disposal canvas avoid replaying the entire prefix on each timer tick.
// Open returns S_FALSE for non-animated-GIF sources; all COM references must
// be released on the creating thread before its COM apartment is uninitialized.
class GifFrameSequence
{
public:
    GifFrameSequence() noexcept;
    ~GifFrameSequence();
    GifFrameSequence(const GifFrameSequence&) = delete;
    GifFrameSequence& operator=(const GifFrameSequence&) = delete;

    HRESULT Open(const wchar_t* path) noexcept;
    void Reset() noexcept;
    // Same viewer thread; transfer retained COM state without allocation.
    void Swap(GifFrameSequence& other) noexcept { impl_.swap(other.impl_); }
    bool IsOpen() const noexcept;

    // Output and metadata are reset on failure. Random access reconstructs
    // the prefix; sequential access uses the retained post-disposal canvas.
    HRESULT ReadFrame(UINT index, DecodedImage& output, UINT& count,
                      UINT& delayMs) noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace pictview::wic

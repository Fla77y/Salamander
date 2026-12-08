// SPDX-FileCopyrightText: 2026 Open Salamander Authors
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "WicImageDecoder.h"

namespace pictview::wic
{
enum class ImageTransform
{
    RotateClockwise,
    RotateCounterclockwise,
    FlipHorizontal,
    FlipVertical,
    Rotate180,
};

// The input is updated only on success. Pixels remain straight-alpha BGRA.
// Rejects inconsistent dimensions, stride, size and unknown transforms.
HRESULT TransformImage(DecodedImage& image, ImageTransform transform) noexcept;
// Copy a nonempty half-open pixel rectangle. The source and destination may
// be the same object; destination is changed only after a complete copy.
HRESULT CopyImageRegion(const DecodedImage& source, const RECT& region,
                        DecodedImage& destination) noexcept;
} // namespace pictview::wic

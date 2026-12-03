/*
 * Copyright (C) 2020 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Colour/AlphaPremultiplication.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"

namespace krys::img
{
  struct ImageOrientation;

  /// @brief Decoded sRGB pixels in memory: one 32-bit ARGB value each (alpha in the high byte, so BGRA in
  /// memory), row after row.
  /// @note An image decoder's backing store shares its bitmap with the images it makes from it, and writes
  /// into it while the frame is still being decoded; any other bitmap doesn't change once it's filled.
  class Bitmap final : public RefCounted<Bitmap>
  {
    KRYS_NON_COPY_MOVABLE(Bitmap);

  private:
    SizeI _size;
    List<uint32> _pixels;
    AlphaPremultiplication _alpha;

  public:
    /// @brief A bitmap of @p size, transparent black.
    KRYS_NODISCARD static Ref<Bitmap> Create(const SizeI &size, AlphaPremultiplication alpha) noexcept;

    /// @brief A bitmap of @p size holding @p pixels, one for each of its pixels.
    KRYS_NODISCARD static Ref<Bitmap> Create(const SizeI &size, List<uint32> pixels,
                                             AlphaPremultiplication alpha) noexcept;

    KRYS_NODISCARD const SizeI &Size() const noexcept
    {
      return _size;
    }

    /// @brief Whether the pixels' colours are multiplied by their alpha.
    KRYS_NODISCARD AlphaPremultiplication Alpha() const noexcept
    {
      return _alpha;
    }

    /// @brief The pixels, `Size().Width()` a row.
    KRYS_NODISCARD Span<const uint32> Pixels() const noexcept
    {
      return _pixels;
    }

    /// @brief The pixels, to fill the bitmap in.
    KRYS_NODISCARD Span<uint32> MutablePixels() noexcept
    {
      return _pixels;
    }

    KRYS_NODISCARD uint32 PixelAt(int32 x, int32 y) const noexcept
    {
      return _pixels[static_cast<size_t>(y) * static_cast<size_t>(_size.Width()) + static_cast<size_t>(x)];
    }

  private:
    Bitmap(const SizeI &size, List<uint32> pixels, AlphaPremultiplication alpha) noexcept;
  };

  /// @brief @p bitmap's pixels laid out as they're drawn with @p orientation, which mustn't be `FromImage`:
  /// transposed if the orientation swaps width and height.
  KRYS_NODISCARD Ref<Bitmap> OrientedBitmap(const Bitmap &bitmap, ImageOrientation orientation) noexcept;

  /// @brief @p bitmap resampled to @p size, which mustn't be empty: each pixel the average of the area of
  /// @p bitmap it covers.
  /// @note Unpremultiplied colours are weighted by their alpha, so transparent pixels add no colour.
  KRYS_NODISCARD Ref<Bitmap> ScaledBitmap(const Bitmap &bitmap, const SizeI &size) noexcept;
}

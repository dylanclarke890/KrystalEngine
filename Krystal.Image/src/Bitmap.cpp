/*
 * Copyright (C) 2024-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Image/Bitmap.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Image/ImageOrientation.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include <algorithm>
#include <cmath>

namespace krys::img
{
  Ref<Bitmap> Bitmap::Create(const SizeI &size, AlphaPremultiplication alpha) noexcept
  {
    return Create(size, List<uint32>(static_cast<size_t>(size.UnclampedArea()), 0u), alpha);
  }

  Ref<Bitmap> Bitmap::Create(const SizeI &size, List<uint32> pixels, AlphaPremultiplication alpha) noexcept
  {
    return AdoptRef(*new Bitmap(size, krys::move(pixels), alpha));
  }

  Bitmap::Bitmap(const SizeI &size, List<uint32> pixels, AlphaPremultiplication alpha) noexcept
      : _size(size), _pixels(krys::move(pixels)), _alpha(alpha)
  {
    krys_debug_assert(_pixels.size() == static_cast<size_t>(_size.UnclampedArea()));
  }

  Ref<Bitmap> OrientedBitmap(const Bitmap &bitmap, ImageOrientation orientation) noexcept
  {
    krys_debug_assert(orientation != ImageOrientation::Orientation::FromImage);
    const auto &sourceSize = bitmap.Size();
    const auto size = orientation.UsesWidthAsHeight() ? sourceSize.TransposedSize() : sourceSize;
    const auto transform = orientation.TransformFromDefault(SizeF(size));
    auto oriented = Bitmap::Create(size, bitmap.Alpha());
    auto pixels = oriented->MutablePixels();
    for (int32 y = 0; y < sourceSize.Height(); ++y)
    {
      for (int32 x = 0; x < sourceSize.Width(); ++x)
      {
        // Map the pixel's centre; every orientation maps whole pixels onto whole pixels.
        const auto mapped =
          transform.MapPoint(PointF(static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f));
        const auto destX = static_cast<int32>(std::floor(mapped.X()));
        const auto destY = static_cast<int32>(std::floor(mapped.Y()));
        if (destX < 0 || destY < 0 || destX >= size.Width() || destY >= size.Height())
        {
          continue;
        }
        pixels[static_cast<size_t>(destY) * static_cast<size_t>(size.Width()) + static_cast<size_t>(destX)] =
          bitmap.PixelAt(x, y);
      }
    }
    return oriented;
  }

  Ref<Bitmap> ScaledBitmap(const Bitmap &bitmap, const SizeI &size) noexcept
  {
    krys_debug_assert(!size.IsEmpty());
    const auto &sourceSize = bitmap.Size();
    const bool premultiplied = bitmap.Alpha() == AlphaPremultiplication::Premultiplied;
    const double scaleX = static_cast<double>(sourceSize.Width()) / size.Width();
    const double scaleY = static_cast<double>(sourceSize.Height()) / size.Height();
    auto scaled = Bitmap::Create(size, bitmap.Alpha());
    auto pixels = scaled->MutablePixels();

    for (int32 y = 0; y < size.Height(); ++y)
    {
      const double top = y * scaleY;
      const double bottom = (y + 1) * scaleY;
      for (int32 x = 0; x < size.Width(); ++x)
      {
        const double left = x * scaleX;
        const double right = (x + 1) * scaleX;
        double area = 0;
        double colourWeight = 0;
        double sums[4] {};
        for (auto sourceY = static_cast<int32>(top);
             sourceY < std::min(static_cast<int32>(std::ceil(bottom)), sourceSize.Height()); ++sourceY)
        {
          const double height = std::min(bottom, sourceY + 1.0) - std::max(top, static_cast<double>(sourceY));
          for (auto sourceX = static_cast<int32>(left);
               sourceX < std::min(static_cast<int32>(std::ceil(right)), sourceSize.Width()); ++sourceX)
          {
            const double weight =
              height * (std::min(right, sourceX + 1.0) - std::max(left, static_cast<double>(sourceX)));
            const auto pixel = bitmap.PixelAt(sourceX, sourceY);
            const double alpha = (pixel >> 24) & 0xFF;
            const double weightOfColour = premultiplied ? weight : weight * alpha / 255;
            area += weight;
            colourWeight += weightOfColour;
            sums[0] += alpha * weight;
            sums[1] += ((pixel >> 16) & 0xFF) * weightOfColour;
            sums[2] += ((pixel >> 8) & 0xFF) * weightOfColour;
            sums[3] += (pixel & 0xFF) * weightOfColour;
          }
        }

        uint32 result = 0;
        for (size_t channel = 0; channel < 4; ++channel)
        {
          const double divisor = channel ? colourWeight : area;
          const auto value = divisor > 0 ? std::lround(sums[channel] / divisor) : 0l;
          result = (result << 8) | static_cast<uint32>(std::clamp(value, 0l, 255l));
        }
        pixels[static_cast<size_t>(y) * static_cast<size_t>(size.Width()) + static_cast<size_t>(x)] = result;
      }
    }
    return scaled;
  }
}

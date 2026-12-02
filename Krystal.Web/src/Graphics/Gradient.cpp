/*
 * Copyright (C) 2006-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2007 Alp Toker <alp@atoker.com>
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

#include "Krystal.Web/Graphics/Gradient.hpp"
#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Paint/PaintTextStream.hpp"

namespace krys::web
{
  Ref<Gradient> Gradient::Create(krys::Gradient gradient) noexcept
  {
    return AdoptRef(*new Gradient(krys::move(gradient)));
  }

  Gradient::Gradient(krys::Gradient gradient) noexcept : _gradient {krys::move(gradient)}
  {
  }

  Gradient::~Gradient() noexcept = default;

  void Gradient::AdjustParametersForTiledDrawing(SizeF &size, RectF &srcRect, const SizeF &spacing) noexcept
  {
    if (srcRect.IsEmpty())
    {
      return;
    }

    if (!spacing.IsZero())
    {
      return;
    }

    krys::SwitchOn(
      _gradient.Shape,
      [&](const LinearGradient &data)
      {
        if (data.Point0.X() == data.Point1.X())
        {
          size.SetWidth(1);
          srcRect.SetWidth(1);
          srcRect.SetX(0);
          return;
        }
        if (data.Point0.Y() != data.Point1.Y())
        {
          return;
        }

        size.SetHeight(1);
        srcRect.SetHeight(1);
        srcRect.SetY(0);
      },
      [](const RadialGradient &) {}, [](const ConicGradient &) {});
  }

  void Gradient::AddColorStop(GradientStop stop) noexcept
  {
    _gradient.Stops.push_back(stop);
    _cachedHash = 0;
  }

  uint32 Gradient::Hash() const noexcept
  {
    if (!_cachedHash)
    {
      auto combine = [](size_t hash, float value)
      {
        return CombineFastHashes(hash, value);
      };
      auto point = [&](size_t hash, const PointF &value)
      {
        return combine(combine(hash, value.X()), value.Y());
      };

      size_t hash = krys::SwitchOn(
        _gradient.Shape,
        [&](const LinearGradient &data) { return point(point(1u, data.Point0), data.Point1); },
        [&](const RadialGradient &data)
        {
          return combine(
            combine(combine(point(point(2u, data.Point0), data.Point1), data.StartRadius), data.EndRadius),
            data.AspectRatio);
        },
        [&](const ConicGradient &data) { return combine(point(3u, data.Point0), data.AngleRadians); });
      hash = CombineFastHashes(hash, _gradient.Interpolation, _gradient.Spread);
      for (const auto &stop : _gradient.Stops)
      {
        hash = combine(hash, stop.Offset);
        const auto [red, green, blue, alpha] = stop.Colour.Unresolved();
        hash = combine(combine(combine(combine(hash, red), green), blue), alpha);
      }
      // Zero means the hash isn't computed yet.
      _cachedHash = static_cast<uint32>(hash) | 1u;
    }
    return _cachedHash;
  }

  GradientStop ToGradientStop(float offset, const Colour &colour) noexcept
  {
    const auto [red, green, blue, alpha] = colour.ToColourTypeLossy<ExtendedSRGBA<float>>().Resolved();
    return {.Offset = offset, .Colour = {red, green, blue, alpha}};
  }

  TextStream &operator<<(TextStream &ts, const Gradient &gradient) noexcept
  {
    return ts << gradient.Get();
  }
}

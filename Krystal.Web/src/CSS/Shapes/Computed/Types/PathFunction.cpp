/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/CSS/Shapes/Computed/Types/PathFunction.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"

#include "Krystal.Core/Containers/TinyLRUCache.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/GeometryUtilities.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include "Krystal.Web/SVG/PathData.hpp"

namespace krys::web::css
{
  // MARK: - Path Caching
  /// @brief Path data scaled by a zoom and moved by an offset, the key of the cache of their paths.
  struct TransformedPathData
  {
    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return Data.IsEmpty();
    }

    KRYS_NODISCARD web::Path ToPath() const noexcept
    {
      auto path = Data.ToPath();
      if (Zoom != 1)
      {
        path.Transform(AffineTransform().Scale(Zoom));
      }
      path.Translate(ToSizeF(Offset));
      return path;
    }

    KRYS_NODISCARD bool operator==(const TransformedPathData &) const noexcept = default;

    svg::PathData Data;
    float Zoom;
    PointF Offset;
  };

  struct TransformedPathDataPolicy : TinyLRUCachePolicy<TransformedPathData, web::Path>
  {
    KRYS_NODISCARD static bool IsKeyNull(const TransformedPathData &key) noexcept
    {
      return key.IsEmpty();
    }

    KRYS_NODISCARD static web::Path CreateValueForKey(const TransformedPathData &key) noexcept
    {
      return key.ToPath();
    }
  };

  KRYS_NODISCARD static web::Path TransformedPath(const svg::PathData &data, float zoom,
                                                  const PointF &offset) noexcept
  {
    // The untransformed path is kept with the path data.
    if (zoom == 1 && offset == PointF {})
    {
      return data.ToPath();
    }

    static NeverDestroyed<TinyLRUCache<TransformedPathData, web::Path, 4, TransformedPathDataPolicy>> cache;
    return cache->Get(TransformedPathData {data, zoom, offset});
  }

  web::Path PathComputation<computed::Path>::operator()(const computed::Path &value, const RectF &boundingBox,
                                                        ZoomFactor zoom) noexcept
  {
    return TransformedPath(value.Data.Value, zoom.Value, boundingBox.Location());
  }

  WindRule WindRuleComputation<computed::Path>::operator()(const computed::Path &value) noexcept
  {
    return (!value.FillRule || *value.FillRule == computed::FillRule::Nonzero) ? WindRule::NonZero
                                                                               : WindRule::EvenOdd;
  }
}

namespace krys::web::css::traits
{
  computed::Path::PathData
    ToComputed<computed::Path::PathData>::operator()(const specified::Path::PathData &value) noexcept
  {
    return {value.Value};
  }

  computed::Path ToComputed<computed::Path>::operator()(const specified::Path &value,
                                                        const ComputationContext &context) noexcept
  {
    return {.FillRule = css::ToComputed<Maybe<computed::FillRule>>(value.FillRule, context),
            .Data = css::ToComputed<computed::Path::PathData>(value.Data, context)};
  }

  void Serialise<computed::Path>::operator()(StringBuilder &builder, const computed::Path &value,
                                             computed::PathConversion conversion) noexcept
  {
    const bool isEvenOdd = css::ComputeWindRule(value) == WindRule::EvenOdd;
    if (conversion == computed::PathConversion::ForceAbsolute)
    {
      SerialisePath(builder, isEvenOdd, value.Data.Value.ToAbsolute());
      return;
    }
    SerialisePath(builder, isEvenOdd, value.Data.Value);
  }

  bool Blend<computed::Path>::CanBlend(const computed::Path &a, const computed::Path &b) noexcept
  {
    return css::ComputeWindRule(a) == css::ComputeWindRule(b)
           && svg::PathData::CanBlend(a.Data.Value, b.Data.Value);
  }

  computed::Path Blend<computed::Path>::operator()(const computed::Path &a, const computed::Path &b,
                                                   const BlendingContext &context) noexcept
  {
    auto blended = svg::PathData::Blend(a.Data.Value, b.Data.Value, static_cast<float>(context.Progress));
    krys_debug_assert(blended);
    return {.FillRule = a.FillRule, .Data = {blended.value_or(svg::PathData {})}};
  }
}

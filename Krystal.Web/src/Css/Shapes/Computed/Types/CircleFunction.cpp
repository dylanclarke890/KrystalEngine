/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Shapes/Computed/Types/CircleFunction.hpp"

#include "Krystal.Core/Containers/TinyLRUCache.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Maths/Geometry/GeometryUtilities.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/LengthPercentageBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberEvaluation.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include <numbers>

namespace krys::web::css
{
  // MARK: - Path Caching
  struct CirclePathPolicy final : public TinyLRUCachePolicy<RectF, web::Path>
  {
  public:
    KRYS_NODISCARD static bool IsKeyNull(const RectF &rect) noexcept
    {
      return rect.IsEmpty();
    }

    KRYS_NODISCARD static web::Path CreateValueForKey(const RectF &rect) noexcept
    {
      web::Path path;
      path.AddEllipseInRect(rect);
      return path;
    }
  };

  static const web::Path &CachedCirclePath(const RectF &rect)
  {
    static NeverDestroyed<TinyLRUCache<RectF, web::Path, 4, CirclePathPolicy>> cache;
    return cache->Get(rect);
  }

  // MARK: - Path Generation
  KRYS_NODISCARD PointF ResolvePosition(const computed::Circle &value, SizeF boxSize,
                                        ZoomFactor zoom) noexcept
  {
    return value.Position ? css::ToUsed<PointF>(*value.Position, boxSize, zoom)
                          : PointF {boxSize.Width() / 2, boxSize.Height() / 2};
  }

  KRYS_NODISCARD float ResolveRadius(const computed::Circle &value, SizeF boxSize, PointF center,
                                     ZoomFactor zoom) noexcept
  {
    return krys::SwitchOn(
      value.Radius, [&](const computed::Circle::Length &length) -> float
      { return css::ToUsed<float>(length, boxSize.DiagonalLength() / std::numbers::sqrt2_v<float>, zoom); },
      [&](const computed::Circle::Extent &extent) -> float
      {
        switch (extent)
        {
          case computed::Circle::Extent::ClosestSide:    return DistanceToClosestSide(center, boxSize);
          case computed::Circle::Extent::FarthestSide:   return DistanceToFarthestSide(center, boxSize);
          case computed::Circle::Extent::ClosestCorner:  return DistanceToClosestCorner(center, boxSize);
          case computed::Circle::Extent::FarthestCorner: return DistanceToFarthestCorner(center, boxSize);
        }
        krys_unreachable();
      });
  }

  KRYS_NODISCARD web::Path PathForCenterCoordinate(const computed::Circle &value, const RectF &boundingBox,
                                                   PointF center, ZoomFactor zoom) noexcept
  {
    auto radius = ResolveRadius(value, boundingBox.Size(), center, zoom);
    auto bounding = RectF {center.X() - radius + boundingBox.X(), center.Y() - radius + boundingBox.Y(),
                           radius * 2, radius * 2};
    return CachedCirclePath(bounding);
  }

  web::Path PathComputation<computed::Circle>::operator()(const computed::Circle &value,
                                                          const RectF &boundingBox, ZoomFactor zoom) noexcept
  {
    return PathForCenterCoordinate(value, boundingBox, ResolvePosition(value, boundingBox.Size(), zoom),
                                   zoom);
  }
}

namespace krys::web::css::traits
{
  bool Blend<computed::Circle>::CanBlend(const computed::Circle &a, const computed::Circle &b) noexcept
  {
    auto canBlendRadius = [](const auto &radiusA, const auto &radiusB)
    {
      return std::visit(krys::CreateVisitor([](const computed::Circle::Length &,
                                               const computed::Circle::Length &) { return true; },
                                            [](const auto &, const auto &)
                                            {
                                              // FIXME: Determine how to interpolate between keywords. See
                                              // bug 125108.
                                              return false;
                                            }),
                        radiusA, radiusB);
    };

    return canBlendRadius(a.Radius, b.Radius) && css::CanBlend(a.Position, b.Position);
  }

  computed::Circle Blend<computed::Circle>::operator()(const computed::Circle &a, const computed::Circle &b,
                                                       const BlendingContext &context) noexcept
  {
    auto blendRadius = [](const auto &radiusA, const auto &radiusB,
                          const BlendingContext &context) -> computed::Circle::RadialSize
    {
      return std::visit(
        krys::CreateVisitor([&](const computed::Circle::Length &lengthA,
                                const computed::Circle::Length &lengthB) -> computed::Circle::RadialSize
                            { return css::Blend(lengthA, lengthB, context); },
                            [&](const auto &a, const auto &) -> computed::Circle::RadialSize { return a; }),
        radiusA, radiusB);
    };

    return {
      .Radius = blendRadius(a.Radius, b.Radius, context),
      .Position = css::Blend(a.Position, b.Position, context),
    };
  }
}

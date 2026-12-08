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

#include "Krystal.Web/Css/Shapes/Computed/CircleFunction.hpp"

#include "Krystal.Core/Containers/TinyLRUCache.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Maths/Geometry/GeometryUtilities.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthPercentageBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"
#include "Krystal.Web/Graphics/Path.hpp"
#include <numbers>

namespace krys::web::style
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
  KRYS_NODISCARD PointF ResolvePosition(const css::computed::Circle &value, SizeF boxSize) noexcept
  {
    return value.Position ? Evaluate<PointF>(*value.Position, boxSize, style::ZoomNeeded {})
                          : PointF {boxSize.Width() / 2, boxSize.Height() / 2};
  }

  KRYS_NODISCARD float ResolveRadius(const css::computed::Circle &value, SizeF boxSize,
                                     PointF center) noexcept
  {
    return krys::SwitchOn(
      value.Radius,
      [&](const css::computed::Circle::Length &length) -> float
      {
        return Evaluate<float>(length, boxSize.DiagonalLength() / std::numbers::sqrt2_v<float>,
                               style::ZoomNeeded {});
      },
      [&](const css::computed::Circle::Extent &extent) -> float
      {
        return krys::SwitchOn(
          extent, [&](css::keywords::ClosestSide) -> float { return DistanceToClosestSide(center, boxSize); },
          [&](css::keywords::FarthestSide) -> float { return DistanceToFarthestSide(center, boxSize); },
          [&](css::keywords::ClosestCorner) -> float { return DistanceToClosestCorner(center, boxSize); },
          [&](css::keywords::FarthestCorner) -> float { return DistanceToFarthestCorner(center, boxSize); });
      });
  }

  KRYS_NODISCARD web::Path PathForCenterCoordinate(const css::computed::Circle &value,
                                                   const RectF &boundingBox, PointF center) noexcept
  {
    auto radius = ResolveRadius(value, boundingBox.Size(), center);
    auto bounding = RectF {center.X() - radius + boundingBox.X(), center.Y() - radius + boundingBox.Y(),
                           radius * 2, radius * 2};
    return CachedCirclePath(bounding);
  }

  web::Path PathComputation<css::computed::Circle>::operator()(const css::computed::Circle &value,
                                                               const RectF &boundingBox) noexcept
  {
    return PathForCenterCoordinate(value, boundingBox, ResolvePosition(value, boundingBox.Size()));
  }
}

namespace krys::web::css
{
  bool traits::Blend<computed::Circle>::CanBlend(const computed::Circle &a,
                                                 const computed::Circle &b) noexcept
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

  computed::Circle traits::Blend<computed::Circle>::operator()(const computed::Circle &a,
                                                               const computed::Circle &b,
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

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

#include "Krystal.Web/Css/Shapes/Computed/Types/EllipseFunction.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

#include "Krystal.Core/Containers/TinyLRUCache.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Maths/Geometry/GeometryUtilities.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Css/Images/Computed/Gradient.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/LengthPercentageBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberEvaluation.hpp"
#include "Krystal.Web/Css/Values/Computed/Position.hpp"
#include "Krystal.Web/Graphics/Path.hpp"

namespace krys::web::css
{
  // MARK: - Path Caching
  struct EllipsePathPolicy final : public TinyLRUCachePolicy<RectF, web::Path>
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

  static const web::Path &CachedEllipsePath(const RectF &rect)
  {
    static NeverDestroyed<TinyLRUCache<RectF, web::Path, 4, EllipsePathPolicy>> cache;
    return cache->Get(rect);
  }

  // MARK: - Path Generation
  KRYS_NODISCARD PointF ResolvePosition(const computed::Ellipse &value, SizeF boxSize,
                                        ZoomFactor zoom) noexcept
  {
    return value.Position ? css::ToUsed<PointF>(*value.Position, boxSize, zoom)
                          : PointF {boxSize.Width() / 2, boxSize.Height() / 2};
  }

  KRYS_NODISCARD SizeF ResolveRadii(const computed::Ellipse &value, SizeF boxSize, PointF center,
                                    ZoomFactor zoom) noexcept
  {
    auto sizeForAxis =
      [&](const computed::Ellipse::RadialSize &radius, float centerValue, float dimensionSize)
    {
      return krys::SwitchOn(
        radius, [&](const computed::Ellipse::Length &length) -> float
        { return css::ToUsed<float>(length, std::abs(dimensionSize), zoom); },
        [&](const computed::Ellipse::Extent &extent) -> float
        {
          switch (extent)
          {
            case computed::Ellipse::Extent::ClosestSide:
              return std::min(std::abs(centerValue), std::abs(dimensionSize - centerValue));
            case computed::Ellipse::Extent::FarthestSide:
              return std::max(std::abs(centerValue), std::abs(dimensionSize - centerValue));
            case computed::Ellipse::Extent::ClosestCorner:  return DistanceToClosestCorner(center, boxSize);
            case computed::Ellipse::Extent::FarthestCorner: return DistanceToFarthestCorner(center, boxSize);
          }
          krys_unreachable();
        });
    };

    return {sizeForAxis(GetPart<0>(value.Radii), center.X(), boxSize.Width()),
            sizeForAxis(GetPart<1>(value.Radii), center.Y(), boxSize.Height())};
  }

  KRYS_NODISCARD web::Path PathForCenterCoordinate(const computed::Ellipse &value, const RectF &boundingBox,
                                                   PointF center, ZoomFactor zoom) noexcept
  {
    auto radii = ResolveRadii(value, boundingBox.Size(), center, zoom);
    auto bounding =
      RectF {center.X() - radii.Width() + boundingBox.X(), center.Y() - radii.Height() + boundingBox.Y(),
             radii.Width() * 2, radii.Height() * 2};
    return CachedEllipsePath(bounding);
  }

  web::Path PathComputation<computed::Ellipse>::operator()(const computed::Ellipse &value,
                                                           const RectF &boundingBox, ZoomFactor zoom) noexcept
  {
    return PathForCenterCoordinate(value, boundingBox, ResolvePosition(value, boundingBox.Size(), zoom),
                                   zoom);
  }
}

namespace krys::web::css::traits
{
  bool Blend<computed::Ellipse>::CanBlend(const computed::Ellipse &a, const computed::Ellipse &b) noexcept
  {
    auto canBlendRadius = [](const auto &radiusA, const auto &radiusB)
    {
      return std::visit(krys::CreateVisitor([](const computed::Ellipse::Length &,
                                               const computed::Ellipse::Length &) { return true; },
                                            [](const auto &, const auto &)
                                            {
                                              // FIXME: Determine how to interpolate between keywords. See
                                              // bug 125108.
                                              return false;
                                            }),
                        radiusA, radiusB);
    };

    return canBlendRadius(GetPart<0>(a.Radii), GetPart<0>(b.Radii))
           && canBlendRadius(GetPart<1>(a.Radii), GetPart<1>(b.Radii))
           && css::CanBlend(a.Position, b.Position);
  }

  computed::Ellipse Blend<computed::Ellipse>::operator()(const computed::Ellipse &a,
                                                         const computed::Ellipse &b,
                                                         const BlendingContext &context) noexcept
  {
    auto blendRadius = [](const auto &radiusA, const auto &radiusB,
                          const BlendingContext &context) -> computed::Ellipse::RadialSize
    {
      return std::visit(
        krys::CreateVisitor([&](const computed::Ellipse::Length &lengthA,
                                const computed::Ellipse::Length &lengthB) -> computed::Ellipse::RadialSize
                            { return css::Blend(lengthA, lengthB, context); },
                            [&](const auto &a, const auto &) -> computed::Ellipse::RadialSize { return a; }),
        radiusA, radiusB);
    };

    return {
      .Radii =
        SpaceSeparated<Array<computed::Ellipse::RadialSize, 2>> {
          blendRadius(GetPart<0>(a.Radii), GetPart<0>(b.Radii), context),
          blendRadius(GetPart<1>(a.Radii), GetPart<1>(b.Radii), context)},
      .Position = css::Blend(a.Position, b.Position, context),
    };
  }
}

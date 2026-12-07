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

#include "Krystal.Web/Css/Modules/Shapes/Computed/PolygonFunction.hpp"

#include "Krystal.Core/Containers/TinyLRUCache.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Maths/Geometry/GeometryUtilities.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"
#include "Krystal.Web/Graphics/Path.hpp"

namespace krys::web::style
{
  // MARK: - Path Caching
  struct PolygonPathPolicy : TinyLRUCachePolicy<List<PointF>, web::Path>
  {
  public:
    KRYS_NODISCARD static bool IsKeyNull(const List<PointF> &points) noexcept
    {
      return points.empty();
    }

    KRYS_NODISCARD static web::Path CreateValueForKey(const List<PointF> &points) noexcept
    {
      return web::Path(points);
    }
  };

  static const web::Path &CachedPolygonPath(const List<PointF> &points)
  {
    static NeverDestroyed<TinyLRUCache<List<PointF>, web::Path, 4, PolygonPathPolicy>> cache;
    return cache->Get(points);
  }

  // MARK: - Path
  web::Path PathComputation<css::computed::Polygon>::operator()(const css::computed::Polygon &value,
                                                                const RectF &boundingBox) noexcept
  {
    auto boundingLocation = boundingBox.Location();
    auto boundingSize = boundingBox.Size();
    List<PointF> points;
    points.reserve(value.Vertices.size());
    for (const auto &vertex : value.Vertices)
    {
      points.push_back(Evaluate<PointF>(vertex, boundingSize, style::ZoomNeeded {}) + boundingLocation);
    }
    return CachedPolygonPath(points);
  }

  // MARK: - Wind Rule
  WindRule
    WindRuleComputation<css::computed::Polygon>::operator()(const css::computed::Polygon &value) noexcept
  {
    return (!value.FillRule || std::holds_alternative<css::keywords::Nonzero>(*value.FillRule))
             ? WindRule::NonZero
             : WindRule::EvenOdd;
  }

  // MARK: - Blending
  bool Blending<css::computed::Polygon>::CanBlend(const css::computed::Polygon &a,
                                                  const css::computed::Polygon &b) noexcept
  {
    return ComputeWindRule(a) == ComputeWindRule(b) && a.Vertices.size() == b.Vertices.size();
  }

  css::computed::Polygon Blending<css::computed::Polygon>::Blend(const css::computed::Polygon &a,
                                                                 const css::computed::Polygon &b,
                                                                 const BlendingContext &context) noexcept
  {
    return {
      .FillRule = a.FillRule,
      .Vertices = krys::web::style::Blend(a.Vertices, b.Vertices, context),
    };
  }
}

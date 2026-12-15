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

#include "Krystal.Web/Css/Shapes/Computed/Types/InsetFunction.hpp"

#include "Krystal.Core/Containers/TinyLRUCache.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Maths/Geometry/GeometryUtilities.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberEvaluation.hpp"
#include "Krystal.Web/Graphics/Path.hpp"

namespace krys::web::css
{
  // MARK: - Path Caching
  struct RoundedInsetPathPolicy : public TinyLRUCachePolicy<RoundedRect, web::Path>
  {
  public:
    KRYS_NODISCARD static bool IsKeyNull(const RoundedRect &rect) noexcept
    {
      return rect.IsEmpty();
    }

    KRYS_NODISCARD static web::Path CreateValueForKey(const RoundedRect &rect) noexcept
    {
      web::Path path;
      path.AddRoundedRect(rect);
      return path;
    }
  };

  static const web::Path &CachedRoundedInsetPath(const RoundedRect &rect)
  {
    static NeverDestroyed<TinyLRUCache<RoundedRect, web::Path, 4, RoundedInsetPathPolicy>> cache;
    return cache->Get(rect);
  }

  web::Path PathComputation<computed::Inset>::operator()(const computed::Inset &value,
                                                         const RectF &boundingBox, ZoomFactor zoom) noexcept
  {
    auto boundingSize = boundingBox.Size();

    auto left = css::ToUsed<float>(value.Insets->Left(), boundingSize.Width(), zoom);
    auto top = css::ToUsed<float>(value.Insets->Top(), boundingSize.Height(), zoom);
    auto rect =
      RectF {left + boundingBox.X(), top + boundingBox.Y(),
             std::max<float>(boundingSize.Width() - left
                               - css::ToUsed<float>(value.Insets->Right(), boundingSize.Width(), zoom),
                             0),
             std::max<float>(boundingSize.Height() - top
                               - css::ToUsed<float>(value.Insets->Bottom(), boundingSize.Height(), zoom),
                             0)};

    auto radii = css::ToUsed<RoundedRect::Radii>(value.Radii, boundingSize, zoom);
    radii.Scale(CalcBorderRadiiConstraintScaleFor(rect, radii));

    return CachedRoundedInsetPath(RoundedRect {rect, radii});
  }
}

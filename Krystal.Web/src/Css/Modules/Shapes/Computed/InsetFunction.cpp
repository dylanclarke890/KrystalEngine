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

#include "Krystal.Web/Css/Modules/Shapes/Computed/InsetFunction.hpp"

#include "Krystal.Core/Containers/TinyLRUCache.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Maths/Geometry/GeometryUtilities.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"
#include "Krystal.Web/Graphics/Path.hpp"

namespace krys::web::style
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

  // MARK: - Path
  web::Path PathComputation<css::computed::Inset>::operator()(const css::computed::Inset &value,
                                                              const RectF &boundingBox) noexcept
  {
    auto boundingSize = boundingBox.Size();

    auto left = Evaluate<float>(value.Insets.Left(), boundingSize.Width(), style::ZoomNeeded {});
    auto top = Evaluate<float>(value.Insets.Top(), boundingSize.Height(), style::ZoomNeeded {});
    auto rect = RectF {
      left + boundingBox.X(), top + boundingBox.Y(),
      std::max<float>(boundingSize.Width() - left
                        - Evaluate<float>(value.Insets.Right(), boundingSize.Width(), style::ZoomNeeded {}),
                      0),
      std::max<float>(boundingSize.Height() - top
                        - Evaluate<float>(value.Insets.Bottom(), boundingSize.Height(), style::ZoomNeeded {}),
                      0)};

    auto radii = Evaluate<RoundedRect::Radii>(value.Radii, boundingSize, style::ZoomNeeded {});
    radii.Scale(CalcBorderRadiiConstraintScaleFor(rect, radii));

    return CachedRoundedInsetPath(RoundedRect {rect, radii});
  }
}

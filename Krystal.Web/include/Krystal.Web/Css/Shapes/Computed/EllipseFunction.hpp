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

#pragma once

#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Web/Css/Images/Generic/RadialExtent.hpp"
#include "Krystal.Web/Css/Shapes/PathComputation.hpp"
#include "Krystal.Web/Css/Shapes/ShapeSerialisation.hpp"
#include "Krystal.Web/Css/Shapes/Specified/EllipseFunction.hpp"
#include "Krystal.Web/Css/Values/Computed/Number.hpp"
#include "Krystal.Web/Css/Values/Computed/Position.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

namespace krys::web::css::computed
{
  struct Ellipse
  {
    using Extent = RadialExtent;
    using Length = computed::LengthPercentage<NonNegative>;
    using RadialSize = Variant<Length, Extent>;

    SpaceSeparated<Array<RadialSize, 2>> Radii;
    Maybe<computed::Position> Position;

    KRYS_NODISCARD bool operator==(const computed::Ellipse &) const noexcept = default;
  };

  using EllipseFunction = FunctionNotation<KeywordId::Ellipse, computed::Ellipse>;

  template <size_t I>
  const auto &get(const computed::Ellipse &value)
  {
    if constexpr (!I)
    {
      return value.Radii;
    }
    else if constexpr (I == 1)
    {
      return value.Position;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Blend<computed::Ellipse>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::Ellipse &, const computed::Ellipse &) noexcept;

    KRYS_NODISCARD computed::Ellipse operator()(const computed::Ellipse &, const computed::Ellipse &,
                                                const BlendingContext &) noexcept;
  };
}

namespace krys::web::css
{
  KRYS_NODISCARD PointF ResolvePosition(const computed::Ellipse &value, SizeF boxSize, ZoomFactor) noexcept;

  KRYS_NODISCARD SizeF ResolveRadii(const computed::Ellipse &, SizeF boxSize, PointF center,
                                    ZoomFactor) noexcept;

  KRYS_NODISCARD web::Path PathForCenterCoordinate(const computed::Ellipse &, const RectF &, PointF,
                                                   ZoomFactor) noexcept;

  template <>
  struct PathComputation<computed::Ellipse>
  {
    KRYS_NODISCARD web::Path operator()(const computed::Ellipse &, const RectF &, ZoomFactor) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::Ellipse, 2)

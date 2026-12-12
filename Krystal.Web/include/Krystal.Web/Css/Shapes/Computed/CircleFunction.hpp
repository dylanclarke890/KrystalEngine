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

#include "Krystal.Web/Css/Images/Generic/RadialExtent.hpp"
#include "Krystal.Web/Css/Shapes/PathComputation.hpp"
#include "Krystal.Web/Css/Shapes/ShapeSerialisation.hpp"
#include "Krystal.Web/Css/Shapes/Specified/CircleFunction.hpp"
#include "Krystal.Web/Css/Values/Computed/Number.hpp"
#include "Krystal.Web/Css/Values/Computed/Position.hpp"

namespace krys::web::css::computed
{
  struct Circle
  {
    using Extent = RadialExtent;
    using Length = computed::LengthPercentage<NonNegative>;
    using RadialSize = Variant<Length, Extent>;

    RadialSize Radius;
    Maybe<computed::Position> Position;

    KRYS_NODISCARD bool operator==(const computed::Circle &) const noexcept = default;
  };

  using CircleFunction = FunctionNotation<KeywordId::Circle, computed::Circle>;

  template <size_t I>
  const auto &get(const computed::Circle &value)
  {
    if constexpr (!I)
    {
      return value.Radius;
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
  struct Blend<computed::Circle>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::Circle &, const computed::Circle &) noexcept;

    KRYS_NODISCARD computed::Circle operator()(const computed::Circle &, const computed::Circle &,
                                               const BlendingContext &) noexcept;
  };
}

namespace krys::web::css
{
  KRYS_NODISCARD PointF ResolvePosition(const computed::Circle &value, SizeF boxSize, ZoomFactor) noexcept;

  KRYS_NODISCARD float ResolveRadius(const computed::Circle &value, SizeF boxSize, PointF center,
                                     ZoomFactor) noexcept;

  KRYS_NODISCARD web::Path PathForCenterCoordinate(const computed::Circle &, const RectF &, PointF,
                                                   ZoomFactor) noexcept;

  template <>
  struct PathComputation<computed::Circle>
  {
    KRYS_NODISCARD web::Path operator()(const computed::Circle &, const RectF &, ZoomFactor) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::Circle, 2)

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

#include "Krystal.Web/Css/Shapes/PathComputation.hpp"
#include "Krystal.Web/Css/Shapes/ShapeSerialisation.hpp"
#include "Krystal.Web/Css/Shapes/Specified/CircleFunction.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Values/Computed/Position.hpp"

namespace krys::web::css::computed
{
  struct Circle
  {
    using Extent = css::specified::Circle::Extent;
    using Length = css::computed::LengthPercentage<css::NonNegative>;
    using RadialSize = Variant<Length, Extent>;

    RadialSize Radius;
    Maybe<css::computed::Position> Position;

    KRYS_NODISCARD bool operator==(const css::computed::Circle &) const noexcept = default;
  };

  using CircleFunction = css::FunctionNotation<css::ValueId::Circle, css::computed::Circle>;

  template <size_t I>
  const auto &get(const css::computed::Circle &value)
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

namespace krys::web::style
{
  KRYS_DEFINE_TYPE_MAPPING(css::specified::Circle, css::computed::Circle)

  KRYS_NODISCARD PointF ResolvePosition(const css::computed::Circle &value, SizeF boxSize) noexcept;
  KRYS_NODISCARD float ResolveRadius(const css::computed::Circle &value, SizeF boxSize,
                                     PointF center) noexcept;

  KRYS_NODISCARD web::Path PathForCenterCoordinate(const css::computed::Circle &, const RectF &,
                                                   PointF) noexcept;

  template <>
  struct PathComputation<css::computed::Circle>
  {
    KRYS_NODISCARD web::Path operator()(const css::computed::Circle &, const RectF &) noexcept;
  };

  template <>
  struct Blending<css::computed::Circle>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::Circle &,
                                        const css::computed::Circle &) noexcept;

    KRYS_NODISCARD static css::computed::Circle
      Blend(const css::computed::Circle &, const css::computed::Circle &, const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::Circle, 2)

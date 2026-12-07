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

#pragma once

#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapper.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Modules/Viewport/ZoomPrimitives.hpp"

namespace krys::web::css::computed
{
  struct PositionX : LengthWrapperBase<LengthPercentage<>>
  {
    using Base::Base;
  };

  struct PositionY : LengthWrapperBase<LengthPercentage<>>
  {
    using Base::Base;
  };

  struct TwoComponentPositionHorizontal
  {
    PositionX Offset;

    KRYS_NODISCARD bool operator==(const TwoComponentPositionHorizontal &) const noexcept = default;
  };
  KRYS_DEFINE_TYPE_WRAPPER_GET(TwoComponentPositionHorizontal, Offset)

  struct TwoComponentPositionVertical
  {
    PositionY Offset;

    KRYS_NODISCARD bool operator==(const TwoComponentPositionVertical &) const noexcept = default;
  };
  KRYS_DEFINE_TYPE_WRAPPER_GET(TwoComponentPositionVertical, Offset)

  /// @brief A computed `<position>`: a horizontal and a vertical length-percentage.
  struct Position
  {
    PositionX X;
    PositionY Y;

    Position(PositionX &&x, PositionY &&y) noexcept : X {krys::move(x)}, Y {krys::move(y)}
    {
    }

    Position(const PositionX &x, const PositionY &y) noexcept : X {x}, Y {y}
    {
    }

    Position(TwoComponentPositionHorizontal &&x, TwoComponentPositionVertical &&y) noexcept
        : X {krys::move(x.Offset)}, Y {krys::move(y.Offset)}
    {
    }

    Position(const TwoComponentPositionHorizontal &x, const TwoComponentPositionVertical &y) noexcept
        : X {x.Offset}, Y {y.Offset}
    {
    }

    Position(PointF point) noexcept : X {PositionX::Fixed {point.X()}}, Y {PositionY::Fixed {point.Y()}}
    {
    }

    Position(css::ValueLiteral<css::LengthUnit::Px> literalX,
             css::ValueLiteral<css::LengthUnit::Px> literalY) noexcept
        : X {literalX}, Y {literalY}
    {
    }

    Position(css::ValueLiteral<css::PercentageUnit::Percentage> literalX,
             css::ValueLiteral<css::PercentageUnit::Percentage> literalY) noexcept
        : X {literalX}, Y {literalY}
    {
    }

    KRYS_NODISCARD bool operator==(const Position &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const Position &position) noexcept
  {
    if constexpr (!I)
    {
      return position.X;
    }
    else if constexpr (I == 1)
    {
      return position.Y;
    }
  }

  // MARK: - Conversion
}

namespace krys::web::style
{
  template <>
  struct ToCSS<css::computed::TwoComponentPositionHorizontal>
  {
    KRYS_NODISCARD css::specified::TwoComponentPositionHorizontal
      operator()(const css::computed::TwoComponentPositionHorizontal &, const RenderStyle &) noexcept;
  };

  template <>
  struct ToStyle<css::specified::TwoComponentPositionHorizontal>
  {
    KRYS_NODISCARD css::computed::TwoComponentPositionHorizontal
      operator()(const css::specified::TwoComponentPositionHorizontal &, const BuilderState &) noexcept;
  };

  template <>
  struct ToCSS<css::computed::TwoComponentPositionVertical>
  {
    KRYS_NODISCARD css::specified::TwoComponentPositionVertical
      operator()(const css::computed::TwoComponentPositionVertical &, const RenderStyle &) noexcept;
  };

  template <>
  struct ToStyle<css::specified::TwoComponentPositionVertical>
  {
    KRYS_NODISCARD css::computed::TwoComponentPositionVertical
      operator()(const css::specified::TwoComponentPositionVertical &, const BuilderState &) noexcept;
  };

  template <>
  struct ToCSS<css::computed::Position>
  {
    KRYS_NODISCARD css::specified::Position operator()(const css::computed::Position &,
                                                       const RenderStyle &) noexcept;
  };

  template <>
  struct ToStyle<css::specified::Position>
  {
    KRYS_NODISCARD css::computed::Position operator()(const css::specified::Position &,
                                                      const BuilderState &) noexcept;
  };

  template <>
  struct ToCSS<css::computed::PositionX>
  {
    KRYS_NODISCARD css::specified::PositionX operator()(const css::computed::PositionX &,
                                                        const RenderStyle &) noexcept;
  };

  template <>
  struct ToStyle<css::specified::PositionX>
  {
    KRYS_NODISCARD css::computed::PositionX operator()(const css::specified::PositionX &,
                                                       const BuilderState &) noexcept;
  };

  template <>
  struct ToCSS<css::computed::PositionY>
  {
    KRYS_NODISCARD css::specified::PositionY operator()(const css::computed::PositionY &,
                                                        const RenderStyle &) noexcept;
  };

  template <>
  struct ToStyle<css::specified::PositionY>
  {
    KRYS_NODISCARD css::computed::PositionY operator()(const css::specified::PositionY &,
                                                       const BuilderState &) noexcept;
  };

  template <>
  struct SpecifiedConversion<css::computed::Position>
  {
    KRYS_NODISCARD css::computed::Position operator()(BuilderState &,
                                                      const css::specified::Position &) noexcept;
  };

  template <>
  struct SpecifiedConversion<css::computed::PositionX>
  {
    KRYS_NODISCARD css::computed::PositionX operator()(BuilderState &,
                                                       const css::specified::PositionX &) noexcept;
  };

  template <>
  struct SpecifiedConversion<css::computed::PositionY>
  {
    KRYS_NODISCARD css::computed::PositionY operator()(BuilderState &,
                                                       const css::specified::PositionY &) noexcept;
  };
}

namespace krys::web::style
{
  // MARK: - Evaluation

  template <>
  struct Evaluation<css::computed::Position, PointF>
  {
    KRYS_NODISCARD PointF operator()(const css::computed::Position &, SizeF, ZoomNeeded) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::PositionX)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::PositionY)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::TwoComponentPositionHorizontal)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::TwoComponentPositionVertical)
KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::Position, 2)

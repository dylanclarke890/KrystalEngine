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
#include "Krystal.Web/Css/Values/Computed/LengthPercentage.hpp"
#include "Krystal.Web/Css/Values/Computed/Number.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Viewport/ZoomPrimitives.hpp"

namespace krys::web::css::computed
{
  struct PositionX : LengthPercentage<>
  {
    using Base = LengthPercentage<>;
    using Base::Base;

    PositionX(const Base &value) noexcept : Base {value}
    {
    }
  };

  struct PositionY : LengthPercentage<>
  {
    using Base = LengthPercentage<>;
    using Base::Base;

    PositionY(const Base &value) noexcept : Base {value}
    {
    }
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

    Position(css::UnitConstant<css::LengthUnit::Px> x, css::UnitConstant<css::LengthUnit::Px> y) noexcept
        : X {x}, Y {y}
    {
    }

    Position(css::UnitConstant<css::PercentageUnit::Percentage> x,
             css::UnitConstant<css::PercentageUnit::Percentage> y) noexcept
        : X {x}, Y {y}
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
}

namespace krys::web::css
{
  template <>
  struct traits::ToSpecified<specified::TwoComponentPositionHorizontal>
  {
    KRYS_NODISCARD specified::TwoComponentPositionHorizontal
      operator()(const computed::TwoComponentPositionHorizontal &, const RenderStyle &) noexcept;
  };

  template <>
  struct traits::ToComputed<computed::TwoComponentPositionHorizontal>
  {
    KRYS_NODISCARD computed::TwoComponentPositionHorizontal
      operator()(const specified::TwoComponentPositionHorizontal &, const style::BuilderState &) noexcept;
  };

  template <>
  struct traits::ToSpecified<specified::TwoComponentPositionVertical>
  {
    KRYS_NODISCARD specified::TwoComponentPositionVertical
      operator()(const computed::TwoComponentPositionVertical &, const RenderStyle &) noexcept;
  };

  template <>
  struct traits::ToComputed<computed::TwoComponentPositionVertical>
  {
    KRYS_NODISCARD computed::TwoComponentPositionVertical
      operator()(const specified::TwoComponentPositionVertical &, const style::BuilderState &) noexcept;
  };

  template <>
  struct traits::ToSpecified<specified::Position>
  {
    KRYS_NODISCARD specified::Position operator()(const computed::Position &, const RenderStyle &) noexcept;
  };

  template <>
  struct traits::ToComputed<computed::Position>
  {
    KRYS_NODISCARD computed::Position operator()(const specified::Position &,
                                                 const style::BuilderState &) noexcept;
  };

  template <>
  struct traits::ToSpecified<specified::PositionX>
  {
    KRYS_NODISCARD specified::PositionX operator()(const computed::PositionX &, const RenderStyle &) noexcept;
  };

  template <>
  struct traits::ToComputed<computed::PositionX>
  {
    KRYS_NODISCARD computed::PositionX operator()(const specified::PositionX &,
                                                  const style::BuilderState &) noexcept;
  };

  template <>
  struct traits::ToSpecified<specified::PositionY>
  {
    KRYS_NODISCARD specified::PositionY operator()(const computed::PositionY &, const RenderStyle &) noexcept;
  };

  template <>
  struct traits::ToComputed<computed::PositionY>
  {
    KRYS_NODISCARD computed::PositionY operator()(const specified::PositionY &,
                                                  const style::BuilderState &) noexcept;
  };
}

namespace krys::web::style
{
  template <>
  struct Evaluation<css::computed::Position, PointF>
  {
    KRYS_NODISCARD PointF operator()(const css::computed::Position &, SizeF, ZoomNeeded) noexcept;
  };
}

namespace krys::web::css
{
  template <>
  struct traits::Serialise<computed::Position> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::PositionX)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::PositionY)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::TwoComponentPositionHorizontal)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::TwoComponentPositionVertical)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::Position, 2)

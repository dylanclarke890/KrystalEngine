/*
 * Copyright (C) 2022 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Images/Generic/Gradient.hpp"
#include "Krystal.Web/CSS/Images/Generic/RadialExtent.hpp"
#include "Krystal.Web/CSS/Images/Specified/Gradient.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Computed/Position.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web
{
  class Gradient;
}

namespace krys::web::css::computed
{
  // MARK: - Common Types

  using HorizontalSide = css::HorizontalSide;
  using VerticalSide = css::VerticalSide;

  // MARK: - Gradient Color Interpolation Definitions.

  using GradientColorInterpolationMethod = css::GradientColorInterpolationMethod;

  // MARK: - Gradient Color Stop Definitions.

  template <typename Stop>
  using GradientColorStopList = CommaSeparated<SmallList<Stop, 2>>;

  template <typename C, typename P>
  struct GradientColorStop
  {
    using ColorType = C;
    using PositionType = P;
    using List = GradientColorStopList<GradientColorStop<C, P>>;

    ColorType Color;
    PositionType Position;

    KRYS_NODISCARD bool operator==(const GradientColorStop<C, P> &) const noexcept = default;
  };

  template <typename C, typename P>
  GradientColorStop(C color, P position) -> GradientColorStop<C, P>;

  using GradientAngularColorStopColor = Markable<computed::Color>;
  using GradientAngularColorStopPosition = Maybe<computed::AnglePercentage<>>;
  using GradientAngularColorStop =
    GradientColorStop<GradientAngularColorStopColor, GradientAngularColorStopPosition>;
  using GradientAngularColorStopList = GradientColorStopList<GradientAngularColorStop>;

  using GradientLinearColorStopColor = Markable<computed::Color>;
  using GradientLinearColorStopPosition = Maybe<computed::LengthPercentage<>>;
  using GradientLinearColorStop =
    GradientColorStop<GradientLinearColorStopColor, GradientLinearColorStopPosition>;
  using GradientLinearColorStopList = GradientColorStopList<GradientLinearColorStop>;

  // MARK: - LinearGradient

  struct LinearGradient
  {
    using GradientLineType = Variant<computed::Angle<>, HorizontalSide, VerticalSide,
                                     SpaceSeparated<AggregateTuple<HorizontalSide, VerticalSide>>>;

    GradientColorInterpolationMethod ColourInterpolationMethod;
    GradientLineType GradientLine;
    GradientLinearColorStopList Stops;

    KRYS_NODISCARD bool operator==(const LinearGradient &) const noexcept = default;
  };

  // MARK: - RadialGradient

  struct RadialGradient
  {
    using Extent = RadialExtent;

    struct Ellipse
    {
      using SizeType = SpaceSeparated<Array<computed::LengthPercentage<NonNegative>, 2>>;
      Variant<SizeType, Extent> Size;
      Maybe<computed::Position> Position;

      KRYS_NODISCARD bool operator==(const Ellipse &) const noexcept = default;
    };

    struct Circle
    {
      using Length = computed::Length<NonNegative>;
      Variant<Length, Extent> Size;
      Maybe<computed::Position> Position;

      KRYS_NODISCARD bool operator==(const Circle &) const noexcept = default;
    };

    using GradientBoxType = Variant<Ellipse, Circle>;

    GradientColorInterpolationMethod ColourInterpolationMethod;
    GradientBoxType GradientBox;
    GradientLinearColorStopList Stops;

    KRYS_NODISCARD bool operator==(const RadialGradient &) const noexcept = default;
  };

  // MARK: - ConicGradient

  struct ConicGradient
  {
    struct GradientBoxType
    {
      Maybe<computed::Angle<>> Angle;
      Maybe<computed::Position> Position;

      KRYS_NODISCARD bool operator==(const GradientBoxType &) const noexcept = default;
    };

    GradientColorInterpolationMethod ColourInterpolationMethod;
    GradientBoxType GradientBox;
    GradientAngularColorStopList Stops;

    KRYS_NODISCARD bool operator==(const ConicGradient &) const noexcept = default;
  };

  // MARK: - Gradient (variant)

  using Gradient = Variant<
    // Linear
    FunctionNotation<KeywordId::LinearGradient, LinearGradient>,
    FunctionNotation<KeywordId::RepeatingLinearGradient, LinearGradient>,

    // Radial
    FunctionNotation<KeywordId::RadialGradient, RadialGradient>,
    FunctionNotation<KeywordId::RepeatingRadialGradient, RadialGradient>,

    // Conic
    FunctionNotation<KeywordId::ConicGradient, ConicGradient>,
    FunctionNotation<KeywordId::RepeatingConicGradient, ConicGradient>>;
}

namespace krys::web::css
{
  // Creates a platform gradient from the style representation.
  KRYS_NODISCARD Ref<web::Gradient> CreatePlatformGradient(const computed::Gradient &, const SizeF &,
                                                           const ComputedStyle &) noexcept;

  // Returns whether it caching based on the gradient's stops is allowed.
  KRYS_NODISCARD bool StopsAreCacheable(const computed::Gradient &) noexcept;

  // Returns whether the gradient is opaque.
  KRYS_NODISCARD bool IsOpaque(const computed::Gradient &, const ComputedStyle &) noexcept;
}

namespace krys::web::css::traits
{
  template <typename C, typename P>
  struct Shape<computed::GradientColorStop<C, P>>
      : TupleShape<&computed::GradientColorStop<C, P>::Color, &computed::GradientColorStop<C, P>::Position>
  {
  };

  template <>
  struct Shape<computed::LinearGradient>
      : TupleShape<&computed::LinearGradient::ColourInterpolationMethod,
                   &computed::LinearGradient::GradientLine, &computed::LinearGradient::Stops>
  {
  };

  template <>
  struct Shape<computed::RadialGradient::Ellipse>
      : TupleShape<&computed::RadialGradient::Ellipse::Size, &computed::RadialGradient::Ellipse::Position>
  {
  };

  template <>
  struct Shape<computed::RadialGradient::Circle>
      : TupleShape<&computed::RadialGradient::Circle::Size, &computed::RadialGradient::Circle::Position>
  {
  };

  template <>
  struct Shape<computed::RadialGradient>
      : TupleShape<&computed::RadialGradient::ColourInterpolationMethod,
                   &computed::RadialGradient::GradientBox, &computed::RadialGradient::Stops>
  {
  };

  template <>
  struct Shape<computed::ConicGradient::GradientBoxType>
      : TupleShape<&computed::ConicGradient::GradientBoxType::Angle,
                   &computed::ConicGradient::GradientBoxType::Position>
  {
  };

  template <>
  struct Shape<computed::ConicGradient>
      : TupleShape<&computed::ConicGradient::ColourInterpolationMethod, &computed::ConicGradient::GradientBox,
                   &computed::ConicGradient::Stops>
  {
  };
}

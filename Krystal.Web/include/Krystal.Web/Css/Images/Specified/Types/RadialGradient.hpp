/*
 * Copyright (C) 2008-2021 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Images/Generic/Gradient.hpp"
#include "Krystal.Web/Css/Images/Generic/RadialExtent.hpp"
#include "Krystal.Web/Css/Images/Specified/Types/GradientColorStop.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Pair.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  // <radial-gradient-syntax> = [ [ [ <radial-shape> || <radial-size> ]? [ at <position> ]? ] ||
  //                             <color-interpolation-method> ]? , <color-stop-list>
  // https://drafts.csswg.org/css-images-4/#typedef-radial-gradient-syntax
  // FIXME: Take css-images-4's two <radial-extent>s for an ellipse.
  struct RadialGradient
  {
    using Extent = RadialExtent;

    struct Ellipse
    {
      using SizeType = SpaceSeparated<Pair<LengthPercentage<NonNegative>>>;

      Variant<SizeType, Extent> Size;
      Maybe<specified::Position> Position;

      KRYS_NODISCARD bool operator==(const Ellipse &) const noexcept = default;
    };

    struct Circle
    {
      using Length = specified::Length<NonNegative>;

      Variant<Length, Extent> Size;
      Maybe<specified::Position> Position;

      KRYS_NODISCARD bool operator==(const Circle &) const noexcept = default;
    };

    using GradientBoxType = Variant<Ellipse, Circle>;

    GradientColorInterpolationMethod ColourInterpolationMethod;
    GradientBoxType GradientBox;
    GradientLinearColorStopList Stops;

    KRYS_NODISCARD bool operator==(const RadialGradient &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::RadialGradient::Ellipse>
  {
    void operator()(StringBuilder &builder, const specified::RadialGradient::Ellipse &ellipse) noexcept;
  };

  template <>
  struct Serialise<specified::RadialGradient::Circle>
  {
    void operator()(StringBuilder &builder, const specified::RadialGradient::Circle &circle) noexcept;
  };

  template <>
  struct Parse<specified::RadialGradient>
  {
    KRYS_NODISCARD Maybe<specified::RadialGradient> operator()(TokenRange &, PropertyParserState &,
                                                               const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::RadialGradient>
  {
    void operator()(StringBuilder &builder, const specified::RadialGradient &gradient) noexcept;
  };

  template <>
  struct Shape<specified::RadialGradient::Ellipse>
      : TupleShape<&specified::RadialGradient::Ellipse::Size, &specified::RadialGradient::Ellipse::Position>
  {
  };

  template <>
  struct Shape<specified::RadialGradient::Circle>
      : TupleShape<&specified::RadialGradient::Circle::Size, &specified::RadialGradient::Circle::Position>
  {
  };

  template <>
  struct Shape<specified::RadialGradient>
      : TupleShape<&specified::RadialGradient::ColourInterpolationMethod,
                   &specified::RadialGradient::GradientBox, &specified::RadialGradient::Stops>
  {
  };
}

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
#include "Krystal.Web/Css/Images/Generic/Gradient.hpp"
#include "Krystal.Web/Css/Images/Specified/Types/GradientColorStop.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  // <conic-gradient-syntax> = [ [ [ from [ <angle> | <zero> ] ]? [ at <position> ]? ] ||
  //                            <color-interpolation-method> ]? , <angular-color-stop-list>
  // https://drafts.csswg.org/css-images-4/#typedef-conic-gradient-syntax
  struct ConicGradient
  {
    struct GradientBoxType
    {
      Maybe<specified::Angle<>> Angle;
      Maybe<specified::Position> Position;

      KRYS_NODISCARD bool operator==(const GradientBoxType &) const noexcept = default;
    };

    GradientColorInterpolationMethod ColourInterpolationMethod;
    GradientBoxType GradientBox;
    GradientAngularColorStopList Stops;

    KRYS_NODISCARD bool operator==(const ConicGradient &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::ConicGradient::GradientBoxType>
  {
    void operator()(StringBuilder &builder,
                    const specified::ConicGradient::GradientBoxType &gradientBox) noexcept;
  };

  template <>
  struct Parse<specified::ConicGradient>
  {
    KRYS_NODISCARD Maybe<specified::ConicGradient> operator()(TokenRange &, PropertyParserState &,
                                                              const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::ConicGradient>
  {
    void operator()(StringBuilder &builder, const specified::ConicGradient &gradient) noexcept;
  };

  template <>
  struct Shape<specified::ConicGradient::GradientBoxType>
      : TupleShape<&specified::ConicGradient::GradientBoxType::Angle,
                   &specified::ConicGradient::GradientBoxType::Position>
  {
  };

  template <>
  struct Shape<specified::ConicGradient>
      : TupleShape<&specified::ConicGradient::ColourInterpolationMethod,
                   &specified::ConicGradient::GradientBox, &specified::ConicGradient::Stops>
  {
  };
}

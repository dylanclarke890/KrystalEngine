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
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Color/Specified/Color.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  template <typename Stop>
  using GradientColorStopList = CommaSeparated<SmallList<Stop, 2>>;

  /// @brief A gradient's colour stop or hint: a hint has no colour, and a stop may have no position.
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

  /// @grammar <angular-color-stop> | <angular-color-hint>
  /// @see https://drafts.csswg.org/css-images-4/#typedef-angular-color-stop-list
  using GradientAngularColorStopColor = Markable<specified::Color>;
  using GradientAngularColorStopPosition = Maybe<AnglePercentage<>>;
  using GradientAngularColorStop =
    GradientColorStop<GradientAngularColorStopColor, GradientAngularColorStopPosition>;
  using GradientAngularColorStopList = GradientColorStopList<GradientAngularColorStop>;

  /// @grammar <linear-color-stop> | <linear-color-hint>
  /// @see https://drafts.csswg.org/css-images-4/#typedef-color-stop-list
  using GradientLinearColorStopColor = Markable<specified::Color>;
  using GradientLinearColorStopPosition = Maybe<LengthPercentage<>>;
  using GradientLinearColorStop =
    GradientColorStop<GradientLinearColorStopColor, GradientLinearColorStopPosition>;
  using GradientLinearColorStopList = GradientColorStopList<GradientLinearColorStop>;
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::GradientAngularColorStop>
  {
    void operator()(StringBuilder &builder, const specified::GradientAngularColorStop &stop) noexcept;
  };

  template <>
  struct Serialise<specified::GradientLinearColorStop>
  {
    void operator()(StringBuilder &builder, const specified::GradientLinearColorStop &stop) noexcept;
  };

  template <typename C, typename P>
  struct Shape<specified::GradientColorStop<C, P>>
      : TupleShape<&specified::GradientColorStop<C, P>::Color, &specified::GradientColorStop<C, P>::Position>
  {
  };
}

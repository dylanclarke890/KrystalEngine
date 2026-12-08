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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Borders/BorderRadiusSerialisation.hpp"
#include "Krystal.Web/Css/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  // <'border-radius'> = <length-percentage [0,∞]>{1,4} [ / <length-percentage [0,∞]>{1,4} ]?
  // https://drafts.csswg.org/css-backgrounds-3/#propdef-border-radius
  struct BorderRadius
  {
    using Axis = SpaceSeparated<Coalescing<Array<LengthPercentage<NonNegative>, 4>>>;
    using Corner = SpaceSeparated<Coalescing<WidthAndHeight<LengthPercentage<NonNegative>>>>;

    Axis Horizontal;
    Axis Vertical;

    KRYS_NODISCARD static BorderRadius DefaultValue() noexcept
    {
      return BorderRadius {
        .Horizontal = {0_css_px, 0_css_px, 0_css_px, 0_css_px},
        .Vertical = {0_css_px, 0_css_px, 0_css_px, 0_css_px},
      };
    }

    KRYS_NODISCARD Corner TopLeft() const noexcept
    {
      return {css::get<0>(Horizontal), css::get<0>(Vertical)};
    }

    KRYS_NODISCARD Corner TopRight() const noexcept
    {
      return {css::get<1>(Horizontal), css::get<1>(Vertical)};
    }

    KRYS_NODISCARD Corner BottomRight() const noexcept
    {
      return {css::get<2>(Horizontal), css::get<2>(Vertical)};
    }

    KRYS_NODISCARD Corner BottomLeft() const noexcept
    {
      return {css::get<3>(Horizontal), css::get<3>(Vertical)};
    }

    KRYS_NODISCARD bool operator==(const BorderRadius &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const BorderRadius &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Horizontal;
    }
    else if constexpr (I == 1)
    {
      return value.Vertical;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::BorderRadius>
  {
    KRYS_NODISCARD Maybe<specified::BorderRadius> operator()(TokenRange &, PropertyParserState &,
                                                             const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::BorderRadius, 2)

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
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Borders/BorderRadiusSerialisation.hpp"
#include "Krystal.Web/CSS/Borders/Specified/BorderCornerRadius.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'border-radius'> = <length-percentage [0,∞]>{1,4} [ / <length-percentage [0,∞]>{1,4} ]?
  /// @see https://drafts.csswg.org/css-borders-4/#propdef-border-radius
  /// @brief The value of the `border-radius` shorthand and of a basic shape's `round`.
  struct BorderRadius
  {
    using Axis = SpaceSeparated<Coalescing<Array<LengthPercentage<NonNegative>, 4>>>;
    using Corner = BorderCornerRadius;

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
      return {css::GetPart<0>(Horizontal), css::GetPart<0>(Vertical)};
    }

    KRYS_NODISCARD Corner TopRight() const noexcept
    {
      return {css::GetPart<1>(Horizontal), css::GetPart<1>(Vertical)};
    }

    KRYS_NODISCARD Corner BottomRight() const noexcept
    {
      return {css::GetPart<2>(Horizontal), css::GetPart<2>(Vertical)};
    }

    KRYS_NODISCARD Corner BottomLeft() const noexcept
    {
      return {css::GetPart<3>(Horizontal), css::GetPart<3>(Vertical)};
    }

    KRYS_NODISCARD bool operator==(const BorderRadius &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  /// @brief As its horizontal radii, then its vertical ones.
  template <>
  struct Shape<specified::BorderRadius>
      : TupleShape<&specified::BorderRadius::Horizontal, &specified::BorderRadius::Vertical>
  {
  };

  template <>
  struct Parse<specified::BorderRadius>
  {
    KRYS_NODISCARD Maybe<specified::BorderRadius> operator()(TokenRange &, PropertyParserState &,
                                                             const NumberParsingOptions &) noexcept;
  };
}

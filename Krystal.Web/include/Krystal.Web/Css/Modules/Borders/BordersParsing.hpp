/*
 * Copyright (C) 2016-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderRadius.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BoxShadowProperty.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/CornerShapeValue.hpp"

namespace krys::web::css::specified
{
  struct BorderImage;
  struct BorderImageOutset;
  struct BorderImageRepeat;
  struct BorderImageSlice;
  struct BorderImageWidth;
  struct BorderRadius;
}

namespace krys::web::css
{
  struct PropertyParserResult;
  struct PropertyParserState;
  class PropertyShorthand;
  class TokenRange;
  class Value;

  namespace parse_property
  {
    // MARK: - Border Radius

    // <'border-radius'> = <length-percentage [0,∞]>{1,4} [ / <length-percentage [0,∞]>{1,4} ]?
    // https://drafts.csswg.org/css-backgrounds/#propdef-border-radius
    KRYS_NODISCARD Maybe<css::specified::BorderRadius>
      ConsumeUnresolvedBorderRadius(TokenRange &tokens, PropertyParserState &state) noexcept;

    // <'border-top-left-radius'> = <length-percentage [0,∞]>{1,2}
    // https://drafts.csswg.org/css-borders-4/#propdef-border-top-left-radius
    /// @brief A corner's radii (also the other physical and the logical corners').
    KRYS_NODISCARD Maybe<css::specified::BorderRadius::Corner>
      ConsumeBorderRadiusCorner(TokenRange &tokens, PropertyParserState &state) noexcept;

    // MARK: - Border Image

    // <'border-image-slice'> = [<number [0,∞]> | <percentage [0,∞]>]{1,4} && fill?
    // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-slice
    KRYS_NODISCARD Maybe<css::specified::BorderImageSlice>
      ConsumeBorderImageSlice(TokenRange &tokens, PropertyParserState &state) noexcept;

    // <'border-image-width'> = [ <length-percentage [0,∞]> | <number [0,∞]> | auto ]{1,4}
    // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-width
    KRYS_NODISCARD Maybe<css::specified::BorderImageWidth>
      ConsumeBorderImageWidth(TokenRange &tokens, PropertyParserState &state) noexcept;

    // <'border-image-outset'> = [ <length [0,∞]> | <number [0,∞]> ]{1,4}
    // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-outset
    KRYS_NODISCARD Maybe<css::specified::BorderImageOutset>
      ConsumeBorderImageOutset(TokenRange &tokens, PropertyParserState &state) noexcept;

    // <'border-image-repeat'> = [ stretch | repeat | round | space ]{1,2}
    // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-repeat
    KRYS_NODISCARD Maybe<css::specified::BorderImageRepeat>
      ConsumeBorderImageRepeat(TokenRange &tokens, PropertyParserState &state) noexcept;

    // https://drafts.csswg.org/css-backgrounds/#border-image
    KRYS_NODISCARD Maybe<css::specified::BorderImage>
      ConsumeBorderImageComponents(TokenRange &tokens, PropertyParserState &state) noexcept;

    /// @brief Adds the longhands of `border-image` or `mask-border` (@p longhands, in its order) for
    /// @p components: each part as its typed value, or null (its initial value) when it's left out.
    void AddBorderImageLonghands(PropertyParserState &state, PropertyParserResult &result,
                                 const css::specified::BorderImage &components,
                                 const Array<PropertyId, 5uz> &longhands) noexcept;

    // MARK: - Shadows

    // <'box-shadow'> = none | <shadow>#
    // https://drafts.csswg.org/css-backgrounds/#propdef-box-shadow
    KRYS_NODISCARD Maybe<css::specified::BoxShadowProperty>
      ConsumeBoxShadow(TokenRange &tokens, PropertyParserState &state) noexcept;

    // MARK: - Shorthands

    /// @brief Parses the `border` shorthand into its longhands.
    // https://drafts.csswg.org/css-borders-4/#propdef-border
    KRYS_NODISCARD bool ConsumeBorderShorthand(TokenRange &tokens, PropertyParserState &state,
                                               const PropertyShorthand &shorthand,
                                               PropertyParserResult &result) noexcept;

    /// @brief Parses the `border-block` shorthand into its longhands.
    // https://drafts.csswg.org/css-borders-4/#propdef-border-block
    KRYS_NODISCARD bool ConsumeBorderBlockShorthand(TokenRange &tokens, PropertyParserState &state,
                                                    const PropertyShorthand &shorthand,
                                                    PropertyParserResult &result) noexcept;

    /// @brief Parses the `border-inline` shorthand into its longhands.
    // https://drafts.csswg.org/css-borders-4/#propdef-border-inline
    KRYS_NODISCARD bool ConsumeBorderInlineShorthand(TokenRange &tokens, PropertyParserState &state,
                                                     const PropertyShorthand &shorthand,
                                                     PropertyParserResult &result) noexcept;

    /// @brief Parses the `border-image` shorthand into its longhands.
    // https://drafts.csswg.org/css-borders-4/#propdef-border-image
    KRYS_NODISCARD bool ConsumeBorderImageShorthand(TokenRange &tokens, PropertyParserState &state,
                                                    const PropertyShorthand &shorthand,
                                                    PropertyParserResult &result) noexcept;

    /// @brief Parses the `border-radius` shorthand into its longhands.
    // https://drafts.csswg.org/css-borders-4/#propdef-border-radius
    KRYS_NODISCARD bool ConsumeBorderRadiusShorthand(TokenRange &tokens, PropertyParserState &state,
                                                     const PropertyShorthand &shorthand,
                                                     PropertyParserResult &result) noexcept;
  }
}

namespace krys::web::css::parse_property
{
  // <corner-shape-value> = round | scoop | bevel | notch | straight | squircle | <superellipse()>
  // https://drafts.csswg.org/css-borders-4/#typedef-corner-shape-value
  KRYS_NODISCARD Maybe<css::specified::CornerShapeValue>
    ConsumeCornerShapeValue(TokenRange &tokens, PropertyParserState &state) noexcept;
}

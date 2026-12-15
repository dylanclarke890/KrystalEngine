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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"

namespace krys::web::css::specified
{
  struct BorderImage;
}

namespace krys::web::css
{
  struct PropertyParserState;
  struct ShorthandResult;
  class PropertyShorthand;
  class TokenRange;

  namespace parse_property
  {
    /// @see https://drafts.csswg.org/css-backgrounds/#border-image
    KRYS_NODISCARD Maybe<specified::BorderImage>
      ConsumeBorderImageComponents(TokenRange &tokens, PropertyParserState &state) noexcept;

    /// @brief Adds the longhands of `border-image` or `mask-border` (@p longhands, in its order) for
    /// @p components: each part as its typed value, or null (its initial value) when it's left out.
    void AddBorderImageLonghands(ShorthandResult &result, const specified::BorderImage &components,
                                 const Array<PropertyId, 5uz> &longhands) noexcept;

    /// @brief Parses the `border` shorthand into its longhands.
    /// @see https://drafts.csswg.org/css-borders-4/#propdef-border
    KRYS_NODISCARD bool ConsumeBorderShorthand(TokenRange &tokens, PropertyParserState &state,
                                               const PropertyShorthand &shorthand,
                                               ShorthandResult &result) noexcept;

    /// @brief Parses the `border-block` shorthand into its longhands.
    /// @see https://drafts.csswg.org/css-borders-4/#propdef-border-block
    KRYS_NODISCARD bool ConsumeBorderBlockShorthand(TokenRange &tokens, PropertyParserState &state,
                                                    const PropertyShorthand &shorthand,
                                                    ShorthandResult &result) noexcept;

    /// @brief Parses the `border-inline` shorthand into its longhands.
    /// @see https://drafts.csswg.org/css-borders-4/#propdef-border-inline
    KRYS_NODISCARD bool ConsumeBorderInlineShorthand(TokenRange &tokens, PropertyParserState &state,
                                                     const PropertyShorthand &shorthand,
                                                     ShorthandResult &result) noexcept;

    /// @brief Parses the `border-image` shorthand into its longhands.
    /// @see https://drafts.csswg.org/css-borders-4/#propdef-border-image
    KRYS_NODISCARD bool ConsumeBorderImageShorthand(TokenRange &tokens, PropertyParserState &state,
                                                    const PropertyShorthand &shorthand,
                                                    ShorthandResult &result) noexcept;

    /// @brief Parses the `border-radius` shorthand into its longhands.
    /// @see https://drafts.csswg.org/css-borders-4/#propdef-border-radius
    KRYS_NODISCARD bool ConsumeBorderRadiusShorthand(TokenRange &tokens, PropertyParserState &state,
                                                     const PropertyShorthand &shorthand,
                                                     ShorthandResult &result) noexcept;
  }
}

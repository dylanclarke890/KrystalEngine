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

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextEmphasisStyle.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextShadowProperty.hpp"

namespace krys::web::css::specified
{
  struct TextDecorationLine;
  struct TextEmphasisPosition;
  struct TextUnderlinePosition;
}

namespace krys::web::css
{
  class PropertyShorthand;
  struct PropertyParserResult;
  struct PropertyParserState;
  class TokenRange;
  class Value;

  namespace parse_property
  {
    // MARK: <'text-shadow'> consuming
    // https://drafts.csswg.org/css-text-decor-3/#propdef-text-shadow
    KRYS_NODISCARD Maybe<css::specified::TextShadowProperty>
      ConsumeTextShadow(TokenRange &tokens, PropertyParserState &state) noexcept;

    /// @brief Parses the `text-decoration-skip` shorthand into its longhands.
    // https://drafts.csswg.org/css-text-decor-4/#propdef-text-decoration-skip
    KRYS_NODISCARD bool ConsumeTextDecorationSkipShorthand(TokenRange &tokens, PropertyParserState &state,
                                                           const PropertyShorthand &shorthand,
                                                           PropertyParserResult &result) noexcept;

    // <'text-decoration-line'> = none | [ underline || overline || line-through || blink ] | spelling-error |
    //                           grammar-error
    // https://drafts.csswg.org/css-text-decor-4/#propdef-text-decoration-line
    KRYS_NODISCARD Maybe<css::specified::TextDecorationLine>
      ConsumeTextDecorationLine(TokenRange &tokens, PropertyParserState &state) noexcept;

    // <'text-emphasis-position'> = [ over | under ] && [ right | left ]?
    // https://drafts.csswg.org/css-text-decor-4/#propdef-text-emphasis-position
    KRYS_NODISCARD Maybe<css::specified::TextEmphasisPosition>
      ConsumeTextEmphasisPosition(TokenRange &tokens, PropertyParserState &state) noexcept;

    // <'text-underline-position'> = auto | [ [ under | from-font ] || [ left | right ] ]
    // https://drafts.csswg.org/css-text-decor-4/#propdef-text-underline-position
    KRYS_NODISCARD Maybe<css::specified::TextUnderlinePosition>
      ConsumeTextUnderlinePosition(TokenRange &tokens, PropertyParserState &state) noexcept;
  }
}

namespace krys::web::css::parse_property
{
  // <'text-emphasis-style'> = none | [ [ filled | open ] || [ dot | circle | double-circle | triangle |
  //                           sesame ] ] | <string>
  // https://drafts.csswg.org/css-text-decor-4/#propdef-text-emphasis-style
  KRYS_NODISCARD Maybe<css::specified::TextEmphasisStyle>
    ConsumeTextEmphasisStyle(TokenRange &tokens, PropertyParserState &state) noexcept;
}

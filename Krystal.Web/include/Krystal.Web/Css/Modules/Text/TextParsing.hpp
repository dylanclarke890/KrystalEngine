/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/HyphenateLimits.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/TextIndent.hpp"

namespace krys::web::css::specified
{
  struct HangingPunctuation;
  struct TextAutospace;
  struct TextTransform;
}

namespace krys::web::css
{
  struct PropertyParserResult;
  struct PropertyParserState;
  class PropertyShorthand;
  class TokenRange;

  namespace parse_property
  {
    /// @brief Parses the `text-wrap` shorthand into its longhands.
    // https://drafts.csswg.org/css-text-4/#propdef-text-wrap
    KRYS_NODISCARD bool ConsumeTextWrapShorthand(TokenRange &tokens, PropertyParserState &state,
                                                 const PropertyShorthand &shorthand,
                                                 PropertyParserResult &result) noexcept;

    /// @brief Parses the `white-space` shorthand into its longhands.
    // https://drafts.csswg.org/css-text-4/#propdef-white-space
    KRYS_NODISCARD bool ConsumeWhiteSpaceShorthand(TokenRange &tokens, PropertyParserState &state,
                                                   const PropertyShorthand &shorthand,
                                                   PropertyParserResult &result) noexcept;

    // <'text-transform'> = none | [ [ capitalize | uppercase | lowercase ] || full-width || full-size-kana ]
    // |
    //                     math-auto
    // https://drafts.csswg.org/css-text-4/#propdef-text-transform
    KRYS_NODISCARD Maybe<css::specified::TextTransform>
      ConsumeTextTransform(TokenRange &tokens, PropertyParserState &state) noexcept;

    // <'hanging-punctuation'> = none | [ first || [ force-end | allow-end ] || last ]
    // https://drafts.csswg.org/css-text-4/#propdef-hanging-punctuation
    KRYS_NODISCARD Maybe<css::specified::HangingPunctuation>
      ConsumeHangingPunctuation(TokenRange &tokens, PropertyParserState &state) noexcept;

    // <'text-autospace'> = normal | auto | no-autospace | [ ideograph-alpha || ideograph-numeric ]
    // https://drafts.csswg.org/css-text-4/#propdef-text-autospace
    KRYS_NODISCARD Maybe<css::specified::TextAutospace>
      ConsumeTextAutospace(TokenRange &tokens, PropertyParserState &state) noexcept;
  }
}

namespace krys::web::css::parse_property
{
  // <'text-indent'> = <length-percentage> && hanging? && each-line?
  // https://drafts.csswg.org/css-text-3/#propdef-text-indent
  KRYS_NODISCARD Maybe<css::specified::TextIndent> ConsumeTextIndent(TokenRange &tokens,
                                                                     PropertyParserState &state) noexcept;

  // <'hyphenate-limit-chars'> = [ auto | <integer [0,∞]> ]{1,3}
  // https://drafts.csswg.org/css-text-4/#propdef-hyphenate-limit-chars
  KRYS_NODISCARD Maybe<css::specified::HyphenateLimitChars>
    ConsumeHyphenateLimitChars(TokenRange &tokens, PropertyParserState &state) noexcept;
}

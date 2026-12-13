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

#include "Krystal.Web/Css/Align/AlignParsing.hpp"
#include "Krystal.Web/Css/Align/Specified/JustifyContent.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/ShorthandResult.hpp"

namespace krys::web::css::parse_property
{
  namespace
  {
    KRYS_NODISCARD bool IsBaselinePositionStart(KeywordId keyword) noexcept
    {
      return keyword == KeywordId::Baseline || keyword == KeywordId::First || keyword == KeywordId::Last;
    }
  }

  bool ConsumeAlignShorthand(TokenRange &tokens, PropertyParserState &state,
                             const PropertyShorthand &shorthand, ShorthandResult &result) noexcept
  {
    // Used to implement the rules in CSS Align for the following shorthands:
    //   <'place-content'> https://drafts.csswg.org/css-align/#propdef-place-content
    //   <'place-items'>   https://drafts.csswg.org/css-align/#propdef-place-items
    //   <'place-self'>    https://drafts.csswg.org/css-align/#propdef-place-self
    //   <'gap'>           https://drafts.csswg.org/css-gaps-1/#propdef-gap

    krys_debug_assert(shorthand.Id() == state.CurrentProperty);
    krys_debug_assert(shorthand.Size() == 2);
    auto longhands = shorthand.Properties();

    auto rangeCopy = tokens;

    auto prop1 = PropertyParsing::ParseStylePropertyLonghand(tokens, longhands[0], state);
    if (!prop1)
    {
      return false;
    }

    if (tokens.IsAtEnd())
    {
      // An omitted justify-content after a <baseline-position>, which it doesn't take, is start.
      if (shorthand.Id() == PropertyId::PlaceContent && IsBaselinePositionStart(rangeCopy.Peek().KeywordId()))
      {
        using JustifyContentPosition = specified::PositionalAlignment<
          specified::OneOf<specified::ContentPosition, keywords::Left, keywords::Right>>;
        result.Add(longhands[0], krys::move(prop1));
        result.Add(longhands[1], specified::JustifyContent {
                                   JustifyContentPosition {Maybe<specified::OverflowPosition> {},
                                                           specified::ContentPosition {keywords::Start {}}}});
        return true;
      }

      // The omitted second value is the first, parsed as the second longhand.
      tokens = rangeCopy;
    }

    auto prop2 = PropertyParsing::ParseStylePropertyLonghand(tokens, longhands[1], state);
    if (!prop2)
    {
      return false;
    }

    result.Add(longhands[0], krys::move(prop1));
    result.Add(longhands[1], krys::move(prop2));

    return true;
  }
}

/*
 * Copyright (C) 2016-2022 Apple Inc. All rights reserved.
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

#include "Krystal.Web/CSS/CounterStyles/CounterStylesParsing.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/CSS/CSSOM/ParserIdioms.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifierExcluding.hpp"
#include "Krystal.Web/CSS/Values/Parsing/Ident.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::parse_property
{
  KRYS_NODISCARD static bool IsPredefinedCounterStyle(KeywordId keywordId) noexcept
  {
    // @see https://drafts.csswg.org/css-counter-styles-3/#predefined-counters

    return keywordId >= KeywordId::Disc && keywordId <= KeywordId::EthiopicNumeric;
  }

  Maybe<CustomIdentifier> ConsumeCounterStyleName(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <counter-style-name> is a <custom-ident> that is not an ASCII case-insensitive match for "none".
    // @see https://drafts.csswg.org/css-counter-styles-3/#typedef-counter-style-name

    auto keywordId = tokens.Peek().KeywordId();
    Maybe<CustomIdentifier> name = Parse<CustomIdentifierExcluding<keywords::None>>(tokens, state);
    if (!name)
    {
      return null;
    }
    // A predefined style's name is lowercase.
    if (IsPredefinedCounterStyle(keywordId))
    {
      name->Value = CSSOMStringAtom {krys::text::ToASCIILower(name->Value.View())};
    }
    return name;
  }

  Maybe<CustomIdentifier> ConsumeCounterStyle(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // @grammar <counter-style> = <counter-style-name> | <symbols()>
    // @see https://drafts.csswg.org/css-counter-styles-3/#typedef-counter-style

    // FIXME: Implement support for `symbols()`.
    return ConsumeCounterStyleName(tokens, state);
  }

  CSSOMStringAtom ConsumeCounterStyleNameInPrelude(TokenRange &prelude, ParserMode mode) noexcept
  {
    // In the context of the prelude of an @counter-style rule, a <counter-style-name> must not be an
    // ASCII case-insensitive match for "decimal", "disc", "square", "circle", "disclosure-open" and
    // "disclosure-closed". No <counter-style-name>, prelude or not, may be an ASCII case-insensitive
    // match for "none".
    // @see https://drafts.csswg.org/css-counter-styles-3/#typedef-counter-style-name

    auto &nameToken = prelude.ConsumeIncludingWhitespace();
    if (!prelude.IsAtEnd())
    {
      return null;
    }

    // Ensure this token is a valid <custom-ident>.
    if (nameToken.Type() != TokenType::Ident || !IsValidCustomIdentifier(nameToken.KeywordId()))
    {
      return null;
    }

    auto id = nameToken.KeywordId();
    if (IdentMatches<KeywordId::None>(id)
        || (!IsUASheetBehavior(mode)
            && IdentMatches<KeywordId::Decimal, KeywordId::Disc, KeywordId::Circle, KeywordId::Square,
                            KeywordId::DisclosureOpen, KeywordId::DisclosureClosed>(id)))
    {
      return null;
    }

    auto name = nameToken.IdentCodePoints();
    return IsPredefinedCounterStyle(nameToken.KeywordId()) ? CSSOMStringAtom(krys::text::ToASCIILower(name))
                                                           : CSSOMStringAtom(name);
  }
}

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

#include "Krystal.Web/Css/Values/Specified/Attr.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::AttrParameters>
    Parse<specified::AttrParameters>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                 const NumberParsingOptions &options) noexcept
  {
    // @grammar <attr-name> = [ <ident-token>? '|' ]? <ident-token>
    // @grammar <attr-type> = type( <syntax> ) | raw-string | number | <attr-unit>
    // @see https://drafts.csswg.org/css-values-5/#funcdef-attr
    if (tokens.Peek().Type() != TokenType::Ident)
    {
      return null;
    }

    auto copy = tokens;
    auto name = copy.ConsumeIncludingWhitespace().IdentCodePoints();
    Maybe<CSSOMString> fallback;
    if (parse_property::ConsumeComma(copy))
    {
      fallback = css::Parse<CSSOMString>(copy, state, options);
      // It's an empty string if it's missing.
      if (fallback && fallback->empty())
      {
        fallback = null;
      }
    }

    tokens = copy;
    return specified::AttrParameters {
      .Name = {state.Context.IsHTMLDocument ? CSSOMStringAtom {krys::text::ToASCIILower(name)}
                                            : CSSOMStringAtom {name}},
      .Fallback = krys::move(fallback),
    };
  }
}

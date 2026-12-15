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

#include "Krystal.Web/CSS/Lists/Specified/Internals/CounterDirectivesParsing.hpp"
#include "Krystal.Web/CSS/Lists/Specified/Types/CounterName.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Parsing/Ident.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::detail
{
  Maybe<specified::CounterDirectives> ParseCounterDirectives(TokenRange &tokens, PropertyParserState &state,
                                                             int defaultValue) noexcept
  {
    if (parse_property::ConsumeIdent<KeywordId::None>(tokens))
    {
      return specified::CounterDirectives {keywords::None {}};
    }

    auto copy = tokens;
    SpaceSeparated<SmallList<specified::CounterDirective, 0>> directives;
    do
    {
      auto name = Parse<specified::CounterName>(copy, state);
      if (!name)
      {
        return null;
      }

      auto value = Parse<specified::Integer<>>(copy, state);
      directives->push_back(specified::CounterDirective {
        .Name = krys::move(*name),
        .Value = value ? krys::move(*value) : specified::Integer<> {IntegerLiteral<> {defaultValue}},
      });
    } while (!copy.IsAtEnd());

    tokens = copy;
    return specified::CounterDirectives {krys::move(directives)};
  }
}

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

#include "Krystal.Web/Css/Borders/Specified/BoxShadow.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/TreeParser.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::BoxShadow> Parse<specified::BoxShadow>::operator()(TokenRange &tokens,
                                                                      PropertyParserState &state,
                                                                      const NumberParsingOptions &) noexcept
  {
    auto rangeCopy = tokens;

    Maybe<specified::Color> color;
    Maybe<specified::Length<AllUnzoomed>> x;
    Maybe<specified::Length<AllUnzoomed>> y;
    Maybe<specified::Length<NonNegativeUnzoomed>> blur;
    Maybe<specified::Length<AllUnzoomed>> spread;
    Maybe<keywords::Inset> inset;

    for (size_t i = 0uz; i < 3uz; i++)
    {
      if (rangeCopy.IsAtEnd())
      {
        break;
      }

      const Token &nextToken = rangeCopy.Peek();
      // If we have come to a comma (e.g. if this range represents a comma-separated list of <shadow>s), we
      // are done parsing this <shadow>.
      if (nextToken.Type() == TokenType::Comma)
      {
        break;
      }

      if (nextToken.ValueId() == ValueId::Inset)
      {
        if (inset)
        {
          return {};
        }

        rangeCopy.DiscardIncludingWhitespace();
        inset = keywords::Inset {};
        continue;
      }

      auto maybeColor = css::Parse<specified::Color>(rangeCopy, state);
      if (maybeColor)
      {
        // If we just parsed a color but already had one, the given token range is
        // not a valid <shadow>.
        if (color)
        {
          return {};
        }

        color = krys::move(*maybeColor);
        continue;
      }

      // If the current token is neither a color nor the `inset` keyword, it must be
      // the lengths component of this value.
      if (x || y || blur || spread)
      {
        // If we've already parsed these lengths, the given value is invalid as there
        // cannot be two lengths components in a single <shadow> value.
        return {};
      }

      x = css::Parse<specified::Length<AllUnzoomed>>(rangeCopy, state);
      if (!x)
      {
        return {};
      }

      y = css::Parse<specified::Length<AllUnzoomed>>(rangeCopy, state);
      if (!y)
      {
        return {};
      }

      const auto &token = rangeCopy.Peek();

      // The explicit check for calc() is unfortunate. This is ensuring that we only fail
      // parsing if there is a length, but it fails the range check.
      if (token.Type() == TokenType::Dimension || token.Type() == TokenType::Number
          || (token.Type() == TokenType::Function && specified::calc::IsCalcFunction(token.FunctionId())))
      {
        blur = css::Parse<specified::Length<NonNegativeUnzoomed>>(rangeCopy, state);
        if (!blur)
        {
          return {};
        }
      }

      if (blur)
      {
        spread = css::Parse<specified::Length<AllUnzoomed>>(rangeCopy, state);
      }
    }

    if (!y)
    {
      return {};
    }

    tokens = rangeCopy;

    return specified::BoxShadow {.Color = krys::move(color),
                                 .Location = {krys::move(*x), krys::move(*y)},
                                 .Blur = krys::move(blur),
                                 .Spread = krys::move(spread),
                                 .Inset = krys::move(inset)};
  }
}

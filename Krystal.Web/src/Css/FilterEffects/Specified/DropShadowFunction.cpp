/*
 * Copyright (C) 2016-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/FilterEffects/Specified/DropShadowFunction.hpp"
#include "Krystal.Web/Css/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::DropShadow> Parse<specified::DropShadow>::operator()(TokenRange &tokens,
                                                                        PropertyParserState &state,
                                                                        const NumberParsingOptions &) noexcept
  {
    auto copy = tokens;

    Maybe<specified::Color> color;
    Maybe<specified::Length<AllUnzoomed>> x;
    Maybe<specified::Length<AllUnzoomed>> y;
    Maybe<specified::Length<NonNegativeUnzoomed>> stdDeviation;

    auto consumeColor = [&] -> bool
    {
      if (color)
      {
        return false;
      }

      auto maybeColor = parse_property::ConsumeColor(copy, state);
      if (!maybeColor)
      {
        return false;
      }

      color = krys::move(*maybeColor);
      return true;
    };

    auto consumeLengths = [&] -> bool
    {
      if (x)
      {
        return false;
      }

      x = css::Parse<specified::Length<AllUnzoomed>>(copy, state);
      if (!x)
      {
        return false;
      }

      y = css::Parse<specified::Length<AllUnzoomed>>(copy, state);
      if (!y)
      {
        return false;
      }

      stdDeviation = css::Parse<specified::Length<NonNegativeUnzoomed>>(copy, state);
      return true;
    };

    while (!copy.IsAtEnd())
    {
      if (consumeColor() || consumeLengths())
      {
        continue;
      }

      break;
    }

    if (!y)
    {
      return {};
    }

    tokens = copy;
    return specified::DropShadow {.Color = krys::move(color),
                                  .Location = {krys::move(*x), krys::move(*y)},
                                  .StdDeviation = krys::move(stdDeviation)};
  }
}

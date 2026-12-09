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

#include "Krystal.Web/Css/TextDecoration/Specified/TextShadow.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::TextShadow> Parse<specified::TextShadow>::operator()(TokenRange &tokens,
                                                                        PropertyParserState &state,
                                                                        const NumberParsingOptions &) noexcept
  {
    // FIXME: CSS Text Decoration 4 has updated text-shadow to use the complete box-shadow grammar:
    // <shadow> = <color>? && [<length>{2} <length [0,∞]>? <length>?] && inset?
    // https://drafts.csswg.org/css-text-decor-4/#propdef-text-shadow

    auto rangeCopy = tokens;

    Maybe<specified::Color> color;
    Maybe<specified::Length<AllUnzoomed>> x;
    Maybe<specified::Length<AllUnzoomed>> y;
    Maybe<specified::Length<NonNegativeUnzoomed>> blur;

    auto consumeOptionalColor = [&] -> bool
    {
      if (color)
      {
        return false;
      }

      auto maybeColor = css::Parse<specified::Color>(rangeCopy, state);
      if (!maybeColor)
      {
        return false;
      }

      color = specified::Color(krys::move(*maybeColor));
      return !!color;
    };

    auto consumeLengths = [&] -> bool
    {
      if (x)
      {
        return false;
      }

      x = css::Parse<specified::Length<AllUnzoomed>>(rangeCopy, state);
      if (!x)
      {
        return false;
      }

      y = css::Parse<specified::Length<AllUnzoomed>>(rangeCopy, state);
      if (!y)
      {
        return false;
      }

      blur = css::Parse<specified::Length<NonNegativeUnzoomed>>(rangeCopy, state);

      return true;
    };

    while (!rangeCopy.IsAtEnd())
    {
      if (consumeOptionalColor() || consumeLengths())
      {
        continue;
      }

      break;
    }

    if (!y)
    {
      return {};
    }

    tokens = rangeCopy;

    return specified::TextShadow {
      .Color = krys::move(color), .Location = {krys::move(*x), krys::move(*y)}, .Blur = krys::move(blur)};
  }
}

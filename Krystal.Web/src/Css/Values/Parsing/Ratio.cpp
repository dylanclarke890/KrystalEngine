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

#include "Krystal.Web/Css/Values/Parsing/Ratio.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Ratio.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::parse_property
{
  // <ratio> = <number [0,∞]> [ / <number [0,∞]> ]?
  // https://drafts.csswg.org/css-values-4/#ratio-value
  Maybe<css::specified::Ratio>
    ConsumeRatioWithBothNumeratorAndDenominator(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    auto rangeCopy = tokens;
    auto numerator = Parse<css::specified::Number<NonNegative>>(rangeCopy, state);
    if (!numerator || !ConsumeSlash(rangeCopy))
    {
      return null;
    }

    auto denominator = Parse<css::specified::Number<NonNegative>>(rangeCopy, state);
    if (!denominator)
    {
      return null;
    }

    tokens = rangeCopy;
    return css::specified::Ratio {krys::move(*numerator), krys::move(*denominator)};
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::Ratio> Parse<specified::Ratio>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                              const NumberParsingOptions &) noexcept
  {
    if (auto ratio = parse_property::ConsumeRatioWithBothNumeratorAndDenominator(tokens, state))
    {
      return ratio;
    }

    auto rangeCopy = tokens;
    auto numerator = css::Parse<specified::Number<NonNegative>>(rangeCopy, state);
    if (!numerator || parse_property::ConsumeSlash(rangeCopy))
    {
      return null;
    }

    tokens = rangeCopy;
    return specified::Ratio {krys::move(*numerator)};
  }
}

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

#include "Krystal.Web/Css/CounterStyles/Specified/AdditiveSymbols.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSymbol.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/ToLengthConversionData.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css
{
  /// @brief The integer's value, calc() resolved without an element.
  template <auto R>
  KRYS_NODISCARD static int64 WeightOf(const specified::Integer<R> &integer) noexcept
  {
    return ToComputed(integer, ToLengthConversionData::WithoutElement()).Value;
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::AdditiveSymbol>
    Parse<specified::AdditiveSymbol>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                 const NumberParsingOptions &options) noexcept
  {
    auto copy = tokens;
    auto integer = css::Parse<specified::Integer<NonNegative>>(copy, state, options);
    auto symbol = css::Parse<specified::CounterStyleSymbol>(copy, state, options);
    if (!integer && symbol)
    {
      integer = css::Parse<specified::Integer<NonNegative>>(copy, state, options);
    }
    if (!integer || !symbol)
    {
      return null;
    }

    tokens = copy;
    return specified::AdditiveSymbol {.Weight = krys::move(*integer), .Symbol = krys::move(*symbol)};
  }

  Maybe<specified::AdditiveSymbols>
    Parse<specified::AdditiveSymbols>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                  const NumberParsingOptions &options) noexcept
  {
    auto copy = tokens;
    auto symbols = css::Parse<decltype(specified::AdditiveSymbols::Value)>(copy, state, options);
    if (!symbols)
    {
      return null;
    }

    // The weights must be strictly descending.
    Maybe<int64> lastWeight;
    for (const auto &symbol : *symbols)
    {
      auto weight = WeightOf(symbol.Weight);
      if (lastWeight && weight >= *lastWeight)
      {
        return null;
      }
      lastWeight = weight;
    }

    tokens = copy;
    return specified::AdditiveSymbols {krys::move(*symbols)};
  }
}

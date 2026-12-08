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

#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleRangeDescriptor.hpp"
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
  KRYS_NODISCARD static int64 BoundOf(const specified::Integer<R> &integer) noexcept
  {
    return ToComputed(integer, ToLengthConversionData::WithoutElement()).Value;
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::CounterStyleRange>
    Parse<specified::CounterStyleRange>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                    const NumberParsingOptions &options) noexcept
  {
    auto copy = tokens;
    auto lower = css::Parse<specified::CounterStyleRangeBound>(copy, state, options);
    if (!lower)
    {
      return null;
    }
    auto upper = css::Parse<specified::CounterStyleRangeBound>(copy, state, options);
    if (!upper)
    {
      return null;
    }

    // The lower bound can't be higher than the upper one.
    const auto *lowerInteger = std::get_if<specified::Integer<>>(&*lower);
    const auto *upperInteger = std::get_if<specified::Integer<>>(&*upper);
    if (lowerInteger && upperInteger && BoundOf(*lowerInteger) > BoundOf(*upperInteger))
    {
      return null;
    }

    tokens = copy;
    return specified::CounterStyleRange {.Lower = krys::move(*lower), .Upper = krys::move(*upper)};
  }
}

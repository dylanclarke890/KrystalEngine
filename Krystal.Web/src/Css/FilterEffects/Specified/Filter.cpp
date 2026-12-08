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

#include "Krystal.Web/Css/FilterEffects/Specified/Filter.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::FilterData>
    Parse<specified::FilterData>::operator()(TokenRange &tokens, PropertyParserState &state,
                                             const NumberParsingOptions &options) noexcept
  {
    auto value = css::Parse<specified::FilterValueKind>(tokens, state, options);
    return value ? Maybe<specified::FilterData> {krys::move(*value)} : null;
  }

  Maybe<specified::Filter> Parse<specified::Filter>::operator()(TokenRange &tokens,
                                                                PropertyParserState &state,
                                                                const NumberParsingOptions &options) noexcept
  {
    if (auto none = css::Parse<keywords::None>(tokens, state, options))
    {
      return specified::Filter {*none};
    }

    // hue-rotate() takes a <zero>.
    auto allowed = options;
    allowed.AllowUnitlessZeroAngle = true;
    auto list = css::Parse<specified::FilterValueList>(tokens, state, allowed);
    return list ? Maybe<specified::Filter> {specified::Filter {krys::move(*list)}} : null;
  }
}

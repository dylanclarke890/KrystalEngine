/*
// Copyright (C) 2016-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Translate.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include <tuple>

namespace krys::web::css::traits
{
  Maybe<specified::TranslateFunction>
    Parse<specified::TranslateFunction>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                    const NumberParsingOptions &options) noexcept
  {
    if (tokens.Peek().FunctionId() != ValueId::Translate)
    {
      return null;
    }

    auto copy = tokens;
    auto args = parse_property::ConsumeFunction(copy);
    auto parameters = css::Parse<decltype(specified::TranslateFunction::Parameters)>(args, state, options);
    if (!parameters || !args.IsAtEnd())
    {
      return null;
    }

    // A second argument of 0 is the same as none.
    auto &y = std::get<1>(**parameters);
    if (y && y->IsKnownZero())
    {
      y = null;
    }

    tokens = copy;
    return specified::TranslateFunction {.Parameters = krys::move(*parameters)};
  }

  Maybe<specified::Transform>
    Parse<specified::Transform>::operator()(TokenRange &tokens, PropertyParserState &state,
                                            const NumberParsingOptions &options) noexcept
  {
    // The functions take a <zero> for an angle.
    auto allowed = options;
    allowed.AllowUnitlessZeroAngle = true;
    auto value = css::Parse<decltype(specified::Transform::Value)>(tokens, state, allowed);
    return value ? Maybe<specified::Transform> {specified::Transform {krys::move(*value)}} : null;
  }
}

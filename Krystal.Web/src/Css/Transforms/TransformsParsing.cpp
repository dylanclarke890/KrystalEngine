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

#include "Krystal.Web/Css/Transforms/TransformsParsing.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Transforms/Computed/Transform.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Transform.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Position.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/ShorthandResult.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Values/Traits/ComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"
#include <tuple>

namespace krys::web::css::parse_property
{
  Maybe<css::computed::Transform> ParseTransformRaw(const CSSOMString &string,
                                                    const ParserContext &context) noexcept
  {
    InputStream inputStream {string};
    Tokenizer tokenizer(inputStream);
    std::ignore = tokenizer.PumpTokenizer();
    auto range = tokenizer.Tokens();

    // Handle leading whitespace.
    range.DiscardWhitespace();

    auto state = PropertyParserState {.Context = context};
    auto parsedValue = Parse<css::specified::Transform>(range, state);
    if (!parsedValue)
    {
      return null;
    }

    // Handle trailing whitespace.
    range.DiscardWhitespace();

    if (!range.IsAtEnd())
    {
      return null;
    }

    auto dummyStyle = RenderStyle::Create();
    auto dummyState = CreateUnique<style::BuilderState>(dummyStyle);

    if (!CollectDependencies(*parsedValue)
           .CanResolveDependenciesWithConversionData(dummyState->CssToLengthConversionData()))
    {
      return null;
    }

    return ToComputed<css::computed::Transform>(*parsedValue, *dummyState);
  }

  bool ConsumeTransformOriginShorthand(TokenRange &tokens, PropertyParserState &state,
                                       const PropertyShorthand &, ShorthandResult &result) noexcept
  {
    if (auto position = ConsumeOneOrTwoComponentPosition(tokens, state))
    {
      auto resultZ = Parse<css::specified::Length<>>(tokens, state);

      auto [positionX, positionY] = Split(krys::move(*position));
      result.Add(PropertyId::TransformOriginX, krys::move(positionX));
      result.Add(PropertyId::TransformOriginY, krys::move(positionY));
      result.Add(PropertyId::TransformOriginZ, resultZ);

      return true;
    }

    return false;
  }

  bool ConsumePerspectiveOriginShorthand(TokenRange &tokens, PropertyParserState &state,
                                         const PropertyShorthand &, ShorthandResult &result) noexcept
  {
    if (auto position = ConsumePosition(tokens, state))
    {
      auto [positionX, positionY] = Split(krys::move(*position));
      result.Add(PropertyId::PerspectiveOriginX, krys::move(positionX));
      result.Add(PropertyId::PerspectiveOriginY, krys::move(positionY));
      return true;
    }

    return false;
  }
}

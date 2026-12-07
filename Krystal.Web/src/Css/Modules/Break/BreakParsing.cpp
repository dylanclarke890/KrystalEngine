/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Break/BreakParsing.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumbers.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::parse_property
{
  namespace
  {
    KRYS_NODISCARD constexpr ValueId MapFromPageBreakBetween(ValueId value) noexcept
    {
      if (value == ValueId::Always)
      {
        return ValueId::Page;
      }

      if (value == ValueId::Auto || value == ValueId::Avoid || value == ValueId::Left
          || value == ValueId::Right)
      {
        return value;
      }

      return ValueId::Invalid;
    }

    KRYS_NODISCARD constexpr ValueId MapFromColumnRegionOrPageBreakInside(ValueId value) noexcept
    {
      if (value == ValueId::Auto || value == ValueId::Avoid)
      {
        return value;
      }

      return ValueId::Invalid;
    }
  }

  bool ConsumePageBreakAfterShorthand(TokenRange &tokens, PropertyParserState &state,
                                      const PropertyShorthand &, PropertyParserResult &result) noexcept
  {
    auto keyword = ConsumeIdentRaw(tokens);
    if (!keyword || !tokens.IsAtEnd())
    {
      return false;
    }

    auto value = MapFromPageBreakBetween(*keyword);
    if (value == ValueId::Invalid)
    {
      return false;
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::BreakAfter,
                                          PropertyParsing::CreateKeywordValue(PropertyId::BreakAfter, value));

    return true;
  }

  bool ConsumePageBreakBeforeShorthand(TokenRange &tokens, PropertyParserState &state,
                                       const PropertyShorthand &, PropertyParserResult &result) noexcept
  {
    auto keyword = ConsumeIdentRaw(tokens);
    if (!keyword || !tokens.IsAtEnd())
    {
      return false;
    }

    auto value = MapFromPageBreakBetween(*keyword);
    if (value == ValueId::Invalid)
    {
      return false;
    }

    result.AddPropertyForCurrentShorthand(
      state, PropertyId::BreakBefore, PropertyParsing::CreateKeywordValue(PropertyId::BreakBefore, value));

    return true;
  }

  bool ConsumePageBreakInsideShorthand(TokenRange &tokens, PropertyParserState &state,
                                       const PropertyShorthand &, PropertyParserResult &result) noexcept
  {
    auto keyword = ConsumeIdentRaw(tokens);
    if (!keyword || !tokens.IsAtEnd())
    {
      return false;
    }

    auto value = MapFromColumnRegionOrPageBreakInside(*keyword);
    if (value == ValueId::Invalid)
    {
      return false;
    }

    result.AddPropertyForCurrentShorthand(
      state, PropertyId::BreakInside, PropertyParsing::CreateKeywordValue(PropertyId::BreakInside, value));

    return true;
  }
}

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumeCount(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::CountOrAuto;
    auto count = MetaConsumer<css::specified::Integer<Positive, uint16>>::Consume(tokens, state);
    if (!count)
    {
      return nullptr;
    }
    return TypedValue<CountOrAuto>::Create(CountOrAuto {krys::move(*count)});
  }
}

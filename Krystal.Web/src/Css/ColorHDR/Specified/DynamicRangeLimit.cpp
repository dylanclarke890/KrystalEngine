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

#include "Krystal.Web/Css/ColorHDR/Specified/DynamicRangeLimit.hpp"
#include "Krystal.Web/Css/ColorHDR/Specified/DynamicRangeLimitMix.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css::specified
{
  // NOTE: All non-template functions must be implemented in the implementation
  // file due to the use of the incomplete type `DynamicRangeLimitMixFunction`.

  DynamicRangeLimit::DynamicRangeLimit(keywords::Standard keyword) noexcept : _value {keyword}
  {
  }

  DynamicRangeLimit::DynamicRangeLimit(keywords::Constrained keyword) noexcept : _value {keyword}
  {
  }

  DynamicRangeLimit::DynamicRangeLimit(keywords::NoLimit keyword) noexcept : _value {keyword}
  {
  }

  DynamicRangeLimit::DynamicRangeLimit(DynamicRangeLimitMixFunction &&mix) noexcept
      : _value {CreateUnique<DynamicRangeLimitMixFunction>(krys::move(mix))}
  {
  }

  DynamicRangeLimit::DynamicRangeLimit(DynamicRangeLimit &&) noexcept = default;

  DynamicRangeLimit &DynamicRangeLimit::operator=(DynamicRangeLimit &&) noexcept = default;

  DynamicRangeLimit::~DynamicRangeLimit() noexcept = default;

  bool DynamicRangeLimit::operator==(const DynamicRangeLimit &) const noexcept = default;
}

namespace krys::web::css
{
  // <dynamic-range-limit-mix-component> = <'dynamic-range-limit'> && <percentage [0,100]>
  KRYS_NODISCARD static Maybe<specified::DynamicRangeLimitMixComponent>
    ParseDynamicRangeLimitMixComponent(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using specified::DynamicRangeLimitMixPercentage;

    auto percentage = Parse<DynamicRangeLimitMixPercentage>(tokens, state);
    auto limit = Parse<specified::DynamicRangeLimit>(tokens, state);
    if (!limit)
    {
      return null;
    }
    if (!percentage)
    {
      percentage = Parse<DynamicRangeLimitMixPercentage>(tokens, state);
      if (!percentage)
      {
        return null;
      }
    }
    return specified::DynamicRangeLimitMixComponent {krys::move(*limit), krys::move(*percentage)};
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::DynamicRangeLimit>
    Parse<specified::DynamicRangeLimit>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                    const NumberParsingOptions &) noexcept
  {
    if (auto keyword =
          css::Parse<Variant<keywords::Standard, keywords::Constrained, keywords::NoLimit>>(tokens, state))
    {
      return krys::SwitchOn(*keyword, [](auto limit) { return specified::DynamicRangeLimit {limit}; });
    }

    if (tokens.Peek().FunctionId() != ValueId::DynamicRangeLimitMix)
    {
      return null;
    }
    auto copy = tokens;
    auto args = parse_property::ConsumeFunction(copy);

    specified::DynamicRangeLimitMixParameters::Container components;
    do
    {
      auto component = ParseDynamicRangeLimitMixComponent(args, state);
      if (!component)
      {
        return null;
      }
      components.push_back(krys::move(*component));
    } while (parse_property::ConsumeComma(args));
    if (!args.IsAtEnd() || components.size() < 2)
    {
      return null;
    }

    tokens = copy;
    return specified::DynamicRangeLimit {
      specified::DynamicRangeLimitMixFunction {specified::DynamicRangeLimitMixFunctionValue {
        specified::DynamicRangeLimitMixParameters {krys::move(components)}}}};
  }
}

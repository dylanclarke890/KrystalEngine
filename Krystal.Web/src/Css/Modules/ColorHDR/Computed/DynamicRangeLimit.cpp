/*
 * Copyright (C) 2025 Sam Weinig. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/ColorHDR/Computed/DynamicRangeLimit.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/ColorHDR/Computed/DynamicRangeLimitMix.hpp"
#include "Krystal.Web/Css/Modules/ColorHDR/Specified/DynamicRangeLimit.hpp"
#include "Krystal.Web/Css/Modules/ColorHDR/Specified/DynamicRangeLimitMix.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/DynamicRangeLimitValue.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/PlatformDynamicRangeLimit.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::css::computed
{
  namespace
  {
    // Resolves a `dynamic-range-limit-mix` function value for the `dynamic-range-limit` property.
    KRYS_NODISCARD DynamicRangeLimit Resolve(DynamicRangeLimitMixFunction &&mix) noexcept
    {
      // https://drafts.csswg.org/css-color-hdr/#computing-dynamic-range-limit
      // This function implements steps 5 and 6 of the algorithm for computing the dynamic
      // range limit value. The first 4 steps are in `ToStyle<css::specified::DynamicRangeLimitMixFunction>`.

      if (mix->Standard == 100_css_percentage)
      {
        return DynamicRangeLimit(css::keywords::Standard {});
      }
      if (mix->Constrained == 100_css_percentage)
      {
        return DynamicRangeLimit(css::keywords::Constrained {});
      }
      if (mix->NoLimit == 100_css_percentage)
      {
        return DynamicRangeLimit(css::keywords::NoLimit {});
      }
      return DynamicRangeLimit(krys::move(mix));
    }
  }

  using namespace css::literals;

  // MARK: - Conversion to platform object

  PlatformDynamicRangeLimit DynamicRangeLimit::ToPlatformDynamicRangeLimit() const noexcept
  {
    return krys::SwitchOn(*this,
                          [&]<typename Kind>(const Kind &kind) -> PlatformDynamicRangeLimit
                          {
                            if constexpr (SameType<Kind, css::keywords::Standard>)
                            {
                              return PlatformDynamicRangeLimit::Standard();
                            }
                            else if constexpr (SameType<Kind, css::keywords::Constrained>)
                            {
                              return PlatformDynamicRangeLimit::Constrained();
                            }
                            else if constexpr (SameType<Kind, css::keywords::NoLimit>)
                            {
                              return PlatformDynamicRangeLimit::NoLimit();
                            }
                            else if constexpr (SameType<Kind, DynamicRangeLimitMixFunction>)
                            {
                              return PlatformDynamicRangeLimit(static_cast<float>(kind->Standard.Value),
                                                               static_cast<float>(kind->Constrained.Value),
                                                               static_cast<float>(kind->NoLimit.Value));
                            }
                          });
  }
}

namespace krys::web::style
{
  // MARK: - Conversion

  css::specified::DynamicRangeLimit
    ToCSS<css::computed::DynamicRangeLimit>::operator()(const css::computed::DynamicRangeLimit &limit,
                                                        const RenderStyle &style) noexcept
  {
    return krys::SwitchOn(limit, [&](const auto &value) -> css::specified::DynamicRangeLimit
                          { return css::specified::DynamicRangeLimit(ConvertToCSS(value, style)); });
  }

  css::computed::DynamicRangeLimit
    ToStyle<css::specified::DynamicRangeLimit>::operator()(const css::specified::DynamicRangeLimit &limit,
                                                           const BuilderState &state) noexcept
  {
    return this->operator()(limit, state.CssToLengthConversionData());
  }

  css::computed::DynamicRangeLimit ToStyle<css::specified::DynamicRangeLimit>::operator()(
    const css::specified::DynamicRangeLimit &limit,
    const css::ToLengthConversionData &conversionData) noexcept
  {
    return krys::SwitchOn(
      limit,
      [&]<css::ValueId Id>(const css::KeywordValueConstant<Id> &keyword) -> css::computed::DynamicRangeLimit
      { return css::computed::DynamicRangeLimit(keyword); },
      [&](const css::specified::DynamicRangeLimitMixFunction &mix) -> css::computed::DynamicRangeLimit
      { return css::computed::Resolve(ConvertToStyle(mix, conversionData)); });
  }

  Ref<css::Value> CSSValueCreation<css::computed::DynamicRangeLimit>::operator()(
    css::ValuePool &, const RenderStyle &style, const css::computed::DynamicRangeLimit &value) noexcept
  {
    return css::DynamicRangeLimitValue::Create(ConvertToCSS(value, style));
  }

  css::computed::DynamicRangeLimit
    CSSValueConversion<css::computed::DynamicRangeLimit>::operator()(BuilderState &state,
                                                                     const css::Value &value) noexcept
  {
    if (auto *primitiveValue = DynamicDowncast<css::PrimitiveValue>(value))
    {
      switch (primitiveValue->ValueId())
      {
        case css::ValueId::Standard:    return css::keywords::Standard {};
        case css::ValueId::Constrained: return css::keywords::Constrained {};
        case css::ValueId::NoLimit:     return css::keywords::NoLimit {};
        default:                        break;
      }

      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::NoLimit {};
    }

    auto *dynamicRangeLimit = RequiredDowncast<css::DynamicRangeLimitValue>(state, value);
    if (!dynamicRangeLimit)
    {
      return css::keywords::NoLimit {};
    }
    return ConvertToStyle(dynamicRangeLimit->GetDynamicRangeLimit(), state);
  }

  // MARK: - Serialisation

  void Serialiser<css::computed::DynamicRangeLimit>::operator()(
    StringBuilder &builder, const css::SerialisationContext &context, const RenderStyle &style,
    const css::computed::DynamicRangeLimit &value) noexcept
  {
    css::Serialise(builder, context, ConvertToCSS(value, style));
  }

  // MARK: - Blending

  css::computed::DynamicRangeLimit
    Blending<css::computed::DynamicRangeLimit>::Blend(const css::computed::DynamicRangeLimit &from,
                                                      const css::computed::DynamicRangeLimit &to,
                                                      const BlendingContext &context) noexcept
  {
    // Blending is defined as "by dynamic-range-limit-mix()". This requires computing the equivalent of:
    //
    //   dynamic-range-limit-mix(`from` (1 - context.Progress) * 100%, `to` context.Progress * 100%)
    //
    // and then resolving that as we would when converting from css::specified::DynamicRangeLimit. Rather than
    // construct a full fledged css::specified::DynamicRangeLimitMixFunction, we can utilize the weighted sum
    // addition functionality to construct just what we need and then resolve that directly.

    css::computed::DynamicRangeLimitMixPercentage fromMixPercentage = (1.0 - context.Progress) * 100.0;
    css::computed::DynamicRangeLimitMixPercentage toMixPercentage = (context.Progress) * 100.0;

    css::computed::DynamicRangeLimitMixFunction function {
      .Parameters = {0_css_percentage, 0_css_percentage, 0_css_percentage}};
    AddWeightedLimitTo(function, from, fromMixPercentage);
    AddWeightedLimitTo(function, to, toMixPercentage);

    return css::computed::Resolve(krys::move(function));
  }
}

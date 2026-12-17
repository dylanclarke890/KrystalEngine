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

#include "Krystal.Web/CSS/ColorHDR/Computed/DynamicRangeLimit.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/ColorHDR/Computed/DynamicRangeLimitMix.hpp"
#include "Krystal.Web/CSS/ColorHDR/Specified/DynamicRangeLimit.hpp"
#include "Krystal.Web/CSS/ColorHDR/Specified/Types/DynamicRangeLimitMixFunction.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/PlatformDynamicRangeLimit.hpp"

namespace krys::web::css::computed
{
  namespace
  {
    // Resolves a `dynamic-range-limit-mix` function value for the `dynamic-range-limit` property.
    KRYS_NODISCARD DynamicRangeLimit Resolve(DynamicRangeLimitMixFunction &&mix) noexcept
    {
      // @see https://drafts.csswg.org/css-color-hdr/#computing-dynamic-range-limit
      // This function implements steps 5 and 6 of the algorithm for computing the dynamic
      // range limit value. The first 4 steps are in `traits::ToComputed<DynamicRangeLimitMixFunction>`.

      if (mix->Standard == 100_css_percentage)
      {
        return DynamicRangeLimit(keywords::Standard {});
      }
      if (mix->Constrained == 100_css_percentage)
      {
        return DynamicRangeLimit(keywords::Constrained {});
      }
      if (mix->NoLimit == 100_css_percentage)
      {
        return DynamicRangeLimit(keywords::NoLimit {});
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
                            if constexpr (SameType<Kind, keywords::Standard>)
                            {
                              return PlatformDynamicRangeLimit::Standard();
                            }
                            else if constexpr (SameType<Kind, keywords::Constrained>)
                            {
                              return PlatformDynamicRangeLimit::Constrained();
                            }
                            else if constexpr (SameType<Kind, keywords::NoLimit>)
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

namespace krys::web::css::traits
{
  computed::DynamicRangeLimit
    ToComputed<computed::DynamicRangeLimit>::operator()(const specified::DynamicRangeLimit &limit,
                                                        const ComputationContext &context) noexcept
  {
    return this->operator()(limit, context.ToLengthConversionData());
  }

  computed::DynamicRangeLimit
    ToComputed<computed::DynamicRangeLimit>::operator()(const specified::DynamicRangeLimit &limit,
                                                        const ToLengthConversionData &conversionData) noexcept
  {
    return krys::SwitchOn(
      limit, [&]<KeywordId Id>(const Keyword<Id> &keyword) -> computed::DynamicRangeLimit
      { return computed::DynamicRangeLimit(keyword); },
      [&](const Indirect<specified::DynamicRangeLimitMixFunction> &mix) -> computed::DynamicRangeLimit
      {
        return computed::Resolve(
          css::ToComputed<computed::DynamicRangeLimitMixFunction>(*mix, conversionData));
      });
  }

  computed::DynamicRangeLimit
    Blend<computed::DynamicRangeLimit>::operator()(const computed::DynamicRangeLimit &from,
                                                   const computed::DynamicRangeLimit &to,
                                                   const BlendingContext &context) noexcept
  {
    // Blending is defined as "by dynamic-range-limit-mix()". This requires computing the equivalent of:
    //
    //   dynamic-range-limit-mix(`from` (1 - context.Progress) * 100%, `to` context.Progress * 100%)
    //
    // and then resolving that as we would when converting from specified::DynamicRangeLimit. Rather than
    // construct a full fledged specified::DynamicRangeLimitMixFunction, we can utilize the weighted sum
    // addition functionality to construct just what we need and then resolve that directly.

    computed::DynamicRangeLimitMixPercentage fromMixPercentage = (1.0 - context.Progress) * 100.0;
    computed::DynamicRangeLimitMixPercentage toMixPercentage = (context.Progress) * 100.0;

    computed::DynamicRangeLimitMixFunction function {
      .Parameters = {0_css_percentage, 0_css_percentage, 0_css_percentage}};
    AddWeightedLimitTo(function, from, fromMixPercentage);
    AddWeightedLimitTo(function, to, toMixPercentage);

    return computed::Resolve(krys::move(function));
  }
}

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

#pragma once

#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"

namespace krys::web::css::specified
{
  struct DynamicRangeLimitMixFunction;
}

namespace krys::web::css::computed
{
  struct DynamicRangeLimit;

  using DynamicRangeLimitMixPercentage = css::computed::Percentage<css::Range {0, 100}>;

  /// @brief The computed `dynamic-range-limit-mix()` percentages of each keyword.
  struct DynamicRangeLimitMixParameters
  {
    DynamicRangeLimitMixPercentage Standard;
    DynamicRangeLimitMixPercentage Constrained;
    DynamicRangeLimitMixPercentage NoLimit;

    KRYS_NODISCARD bool operator==(const DynamicRangeLimitMixParameters &) const noexcept = default;
  };

  using DynamicRangeLimitMixFunction =
    css::FunctionNotation<css::ValueId::DynamicRangeLimitMix, DynamicRangeLimitMixParameters>;

  template <size_t I>
  KRYS_NODISCARD const auto &get(const DynamicRangeLimitMixParameters &value) noexcept
  {
    if constexpr (I == 0)
    {
      return value.Standard;
    }
    else if constexpr (I == 1)
    {
      return value.Constrained;
    }
    else if constexpr (I == 2)
    {
      return value.NoLimit;
    }
  }

  // Overload of operator== for UniquePtr<DynamicRangeLimitMixFunction> to make DynamicRangeLimit::Kind's
  // operator== work.
  // FIXME: Replace use of direct UniquePtr with something like std::indirect from
  // https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2025/p3019r12.pdf to get this for free.
  KRYS_NODISCARD inline bool operator==(const UniquePtr<DynamicRangeLimitMixFunction> &a,
                                        const UniquePtr<DynamicRangeLimitMixFunction> &b) noexcept
  {
    return a.get() == b.get() || (a && b && *a == *b);
  }

  /// @brief Adds the `DynamicRangeLimit` to the `DynamicRangeLimitMixFunction` weighted by the `Percentage`.
  void AddWeightedLimitTo(DynamicRangeLimitMixFunction &addingTo, const DynamicRangeLimit &limit,
                          const DynamicRangeLimitMixPercentage &mixPercentage) noexcept;
}

namespace krys::web::style
{
  // MARK: Conversion

  template <>
  struct ToCSS<css::computed::DynamicRangeLimitMixFunction>
  {
    KRYS_NODISCARD css::specified::DynamicRangeLimitMixFunction
      operator()(const css::computed::DynamicRangeLimitMixFunction &mix, const RenderStyle &style) noexcept;
  };

  template <>
  struct ToStyle<css::specified::DynamicRangeLimitMixFunction>
  {
    KRYS_NODISCARD css::computed::DynamicRangeLimitMixFunction
      operator()(const css::specified::DynamicRangeLimitMixFunction &mix, const BuilderState &state) noexcept;

    KRYS_NODISCARD css::computed::DynamicRangeLimitMixFunction
      operator()(const css::specified::DynamicRangeLimitMixFunction &mix,
                 const css::ToLengthConversionData &conversionData) noexcept;
  };
}

KRYS_DEFINE_COMMA_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::DynamicRangeLimitMixParameters,
                                                   3)

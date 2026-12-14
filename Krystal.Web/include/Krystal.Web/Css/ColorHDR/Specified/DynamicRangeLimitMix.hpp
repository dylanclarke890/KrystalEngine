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

#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/ColorHDR/Specified/DynamicRangeLimit.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Pair.hpp"

namespace krys::web::css::specified
{
  // dynamic-range-limit-mix() =
  //   dynamic-range-limit-mix( [ <'dynamic-range-limit'> && <percentage [0,100]> ]#{2,} )
  // https://drafts.csswg.org/css-color-hdr/#dynamic-range-limit-mix
  using DynamicRangeLimitMixPercentage = specified::Percentage<NumericRange {0, 100}>;
  using DynamicRangeLimitMixComponent =
    SpaceSeparated<Pair<DynamicRangeLimit, DynamicRangeLimitMixPercentage>>;
  using DynamicRangeLimitMixParameters = CommaSeparated<SmallList<DynamicRangeLimitMixComponent, 0>>;

  struct DynamicRangeLimitMixFunctionValue
      : Function<keywords::DynamicRangeLimitMix, DynamicRangeLimitMixParameters>
  {
  };

  /// @brief Wraps the function so `DynamicRangeLimit.hpp` can forward-declare it.
  struct DynamicRangeLimitMixFunction
  {
    DynamicRangeLimitMixFunctionValue Value;

    KRYS_NODISCARD bool operator==(const DynamicRangeLimitMixFunction &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(DynamicRangeLimitMixFunction, Value);

  // Overload of operator== for UniquePtr<DynamicRangeLimitMixFunction> to make DynamicRangeLimit::Kind's
  // operator== work.
  // FIXME: Replace use of direct UniquePtr with something like std::indirect from
  // https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2025/p3019r12.pdf to get this for free.
  KRYS_NODISCARD inline bool operator==(const UniquePtr<DynamicRangeLimitMixFunction> &a,
                                        const UniquePtr<DynamicRangeLimitMixFunction> &b) noexcept
  {
    return a.get() == b.get() || (a && b && *a == *b);
  }
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::DynamicRangeLimitMixFunction)

/*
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

#pragma once

#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"

namespace krys::web::css
{
  enum class AngleUnit : uint8;
  enum class AnglePercentageUnit : uint8;
  enum class FlexUnit : uint8;
  enum class FrequencyUnit : uint8;
  enum class IntegerUnit : uint8;
  enum class LengthUnit : uint8;
  enum class LengthPercentageUnit : uint8;
  enum class NumberUnit : uint8;
  enum class PercentageUnit : uint8;
  enum class ResolutionUnit : uint8;
  enum class TimeUnit : uint8;
}

namespace krys::web::css::computed
{
  template <typename U, NumericRange R, typename V>
  struct PrimitiveNumeric;

  /// @brief What a computed number in @p U is stored as, unless its property says otherwise.
  template <typename U>
  using DefaultValueType = conditional_t<
    SameType<U, IntegerUnit>, int,
    conditional_t<SameAsAnyOf<U, LengthUnit, LengthPercentageUnit, AnglePercentageUnit>, float, double>>;

  template <NumericRange R = All, typename V = DefaultValueType<IntegerUnit>>
  using Integer = PrimitiveNumeric<IntegerUnit, R, V>;

  template <NumericRange R = All, typename V = DefaultValueType<NumberUnit>>
  using Number = PrimitiveNumeric<NumberUnit, R, V>;

  template <NumericRange R = All, typename V = DefaultValueType<PercentageUnit>>
  using Percentage = PrimitiveNumeric<PercentageUnit, R, V>;

  template <NumericRange R = All, typename V = DefaultValueType<AngleUnit>>
  using Angle = PrimitiveNumeric<AngleUnit, R, V>;

  template <NumericRange R = All, typename V = DefaultValueType<LengthUnit>>
  using Length = PrimitiveNumeric<LengthUnit, R, V>;

  template <NumericRange R = All, typename V = DefaultValueType<TimeUnit>>
  using Time = PrimitiveNumeric<TimeUnit, R, V>;

  template <NumericRange R = All, typename V = DefaultValueType<FrequencyUnit>>
  using Frequency = PrimitiveNumeric<FrequencyUnit, R, V>;

  template <NumericRange R = NonNegative, typename V = DefaultValueType<ResolutionUnit>>
  using Resolution = PrimitiveNumeric<ResolutionUnit, R, V>;

  template <NumericRange R = All, typename V = DefaultValueType<FlexUnit>>
  using Flex = PrimitiveNumeric<FlexUnit, R, V>;

  template <NumericRange R = All, typename V = DefaultValueType<AnglePercentageUnit>>
  using AnglePercentage = PrimitiveNumeric<AnglePercentageUnit, R, V>;

  template <NumericRange R = All, typename V = DefaultValueType<LengthPercentageUnit>>
  using LengthPercentage = PrimitiveNumeric<LengthPercentageUnit, R, V>;
}

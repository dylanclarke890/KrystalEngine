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

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  // <steps-easing-function> = steps( <integer>, <steps-easing-function-position>? )
  // <steps-easing-function-position> = jump-start | jump-end | jump-none | jump-both | start | end
  //
  // with range constraints, this is:
  //
  // <steps-easing-function> = steps( <integer [1,∞]>, jump-start )
  //                         | steps( <integer [1,∞]>, jump-end )
  //                         | steps( <integer [1,∞]>, jump-both )
  //                         | steps( <integer [1,∞]>, start )
  //                         | steps( <integer [1,∞]>, end )
  //                         | steps( <integer [2,∞]>, jump-none )
  // https://drafts.csswg.org/css-easing-2/#funcdef-steps
  struct StepsEasingParameters
  {
    enum class ShouldSerialiseKeyword : bool
    {
      No,
      Yes,
    };

    template <typename T, typename TKeyword, auto TShouldSerialiseKeyword = ShouldSerialiseKeyword::Yes>
    struct Kind
    {
      constexpr static TKeyword Keyword = TKeyword {};

      T Steps;

      KRYS_NODISCARD constexpr bool operator==(const Kind &) const noexcept = default;
    };

    using JumpStart = Kind<Integer<Positive>, keywords::JumpStart>;
    using JumpEnd = Kind<Integer<Positive>, keywords::JumpEnd, ShouldSerialiseKeyword::No>;
    using JumpBoth = Kind<Integer<Positive>, keywords::JumpBoth>;
    using Start = Kind<Integer<Positive>, keywords::Start>;
    using End = Kind<Integer<Positive>, keywords::End, ShouldSerialiseKeyword::No>;
    using JumpNone = Kind<Integer<NumericRange {2, NumericRange::Inf}>, keywords::JumpNone>;

    Variant<JumpStart, JumpEnd, JumpBoth, Start, End, JumpNone> Value;

    KRYS_NODISCARD constexpr bool operator==(const StepsEasingParameters &) const noexcept = default;
  };

  struct StepsEasingFunction : Function<keywords::Steps, StepsEasingParameters>
  {
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(StepsEasingParameters, Value)

  template <size_t I, typename T, typename TKeyword, auto TShouldSerialiseKeyword>
  KRYS_NODISCARD constexpr const auto &
    get(const StepsEasingParameters::Kind<T, TKeyword, TShouldSerialiseKeyword> &value) noexcept
  {
    return value.Steps;
  }
}

namespace krys::web::css::traits
{
  /// @brief The number of steps and their position, which is `end` when it's left out.
  template <>
  struct Parse<specified::StepsEasingParameters>
  {
    KRYS_NODISCARD Maybe<specified::StepsEasingParameters> operator()(TokenRange &, PropertyParserState &,
                                                                      const NumberParsingOptions &) noexcept;
  };

  template <typename T, typename TKeyword, auto TShouldSerialiseKeyword>
  struct Serialise<specified::StepsEasingParameters::Kind<T, TKeyword, TShouldSerialiseKeyword>>
  {
    void operator()(
      StringBuilder &builder,
      const specified::StepsEasingParameters::Kind<T, TKeyword, TShouldSerialiseKeyword> &value) noexcept
    {
      css::Serialise(builder, value.Steps);
      if constexpr (TShouldSerialiseKeyword == specified::StepsEasingParameters::ShouldSerialiseKeyword::Yes)
      {
        builder.Append(u8", ");
        css::Serialise(builder, value.Keyword);
      }
    }
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::StepsEasingParameters, 1)

namespace std
{
  template <typename T, typename TKeyword, auto TShouldSerialiseKeyword>
  class tuple_size<
    krys::web::css::specified::StepsEasingParameters::Kind<T, TKeyword, TShouldSerialiseKeyword>>
      : public std::integral_constant<size_t, 1>
  {
  };

  template <size_t I, typename T, typename TKeyword, auto TShouldSerialiseKeyword>
  class tuple_element<
    I, krys::web::css::specified::StepsEasingParameters::Kind<T, TKeyword, TShouldSerialiseKeyword>>
  {
  public:
    using type = T;
  };
}

template <typename T, typename TKeyword, auto TShouldSerialiseKeyword>
constexpr inline bool krys::web::css::TreatAsTupleLike<
  krys::web::css::specified::StepsEasingParameters::Kind<T, TKeyword, TShouldSerialiseKeyword>> = true;

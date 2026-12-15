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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AllOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar linear() = linear( [ <number> && <percentage>{0,2} ]# )
  /// @see https://drafts.csswg.org/css-easing-2/#funcdef-linear
  /// @brief Where a stop starts, and where it ends if it holds its output: `<percentage>{1,2}`.
  struct LinearStopLength : Sequence<Percentage<>, Maybe<Percentage<>>>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const Percentage<> &Input() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<Percentage<>> &Extra() const noexcept
    {
      return Get<1>();
    }
  };

  struct LinearEasingParameters
  {
    /// @brief `<number> && <percentage>{0,2}`.
    struct Stop : AllOf<Number<>, Maybe<LinearStopLength>>
    {
      using Length = LinearStopLength;

      using AllOf::AllOf;

      KRYS_NODISCARD const Number<> &Output() const noexcept
      {
        return Get<0>();
      }

      KRYS_NODISCARD const Maybe<LinearStopLength> &Input() const noexcept
      {
        return Get<1>();
      }
    };

    CommaSeparated<SmallList<Stop, 0>> Stops;

    KRYS_NODISCARD constexpr bool operator==(const LinearEasingParameters &) const noexcept = default;
  };

  struct LinearEasingFunction : Function<keywords::Linear, LinearEasingParameters>
  {
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<specified::LinearEasingParameters> : TupleShape<&specified::LinearEasingParameters::Stops>
  {
  };

  /// @brief One stop or more.
  template <>
  struct Parse<specified::LinearEasingParameters>
  {
    KRYS_NODISCARD Maybe<specified::LinearEasingParameters> operator()(TokenRange &, PropertyParserState &,
                                                                       const NumberParsingOptions &) noexcept;
  };
}

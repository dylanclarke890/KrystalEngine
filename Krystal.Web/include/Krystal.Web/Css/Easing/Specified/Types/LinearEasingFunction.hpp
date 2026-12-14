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
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  // linear() = linear( [ <number> && <percentage>{0,2} ]# )
  // https://drafts.csswg.org/css-easing-2/#funcdef-linear
  struct LinearEasingParameters
  {
    struct Stop
    {
      struct Length
      {
        Percentage<> Input;
        Maybe<Percentage<>> Extra;

        KRYS_NODISCARD constexpr bool operator==(const Length &) const noexcept = default;
      };

      Number<> Output;
      Maybe<Length> Input;

      KRYS_NODISCARD constexpr bool operator==(const Stop &) const noexcept = default;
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
  struct Shape<specified::LinearEasingParameters>
      : SingleValueTuple<&specified::LinearEasingParameters::Stops>
  {
  };

  template <>
  struct Shape<specified::LinearEasingParameters::Stop>
      : TupleShape<&specified::LinearEasingParameters::Stop::Output,
                   &specified::LinearEasingParameters::Stop::Input>
  {
  };

  template <>
  struct Shape<specified::LinearEasingParameters::Stop::Length>
      : TupleShape<&specified::LinearEasingParameters::Stop::Length::Input,
                   &specified::LinearEasingParameters::Stop::Length::Extra>
  {
  };

  /// @brief One stop or more.
  template <>
  struct Parse<specified::LinearEasingParameters>
  {
    KRYS_NODISCARD Maybe<specified::LinearEasingParameters> operator()(TokenRange &, PropertyParserState &,
                                                                       const NumberParsingOptions &) noexcept;
  };

  /// @brief `<number> <percentage>{0,2}`.
  template <>
  struct Parse<specified::LinearEasingParameters::Stop> : ParseParts<specified::LinearEasingParameters::Stop>
  {
  };

  template <>
  struct Parse<specified::LinearEasingParameters::Stop::Length>
      : ParseParts<specified::LinearEasingParameters::Stop::Length>
  {
  };

  template <>
  struct Serialise<specified::LinearEasingParameters::Stop> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct Serialise<specified::LinearEasingParameters::Stop::Length>
      : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

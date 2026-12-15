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
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  // <horizontal-line-command> = hline [ to [ <length-percentage> | left | center | right | x-start | x-end ]
  //                                  | by <length-percentage> ]
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-hv-line-command
  // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2426552611
  struct HLineCommand
  {
    constexpr static auto Name = KeywordId::Hline;

    struct To
    {
      constexpr static auto Affinity = keywords::To {};

      TwoComponentPositionHorizontal Offset;

      KRYS_NODISCARD bool operator==(const To &) const noexcept = default;
    };

    struct By
    {
      constexpr static auto Affinity = keywords::By {};

      LengthPercentage<> Offset;

      KRYS_NODISCARD bool operator==(const By &) const noexcept = default;
    };

    Variant<To, By> ToBy;

    KRYS_NODISCARD bool operator==(const HLineCommand &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::HLineCommand::To> : ParseAfterKeyword<specified::HLineCommand::To, keywords::To>
  {
  };

  template <>
  struct Parse<specified::HLineCommand::By> : ParseAfterKeyword<specified::HLineCommand::By, keywords::By>
  {
  };

  template <>
  struct Parse<specified::HLineCommand> : ParseAfterKeyword<specified::HLineCommand, keywords::Hline>
  {
  };

  template <>
  struct Shape<specified::HLineCommand::By> : SingleValueTuple<&specified::HLineCommand::By::Offset>
  {
  };

  template <>
  struct Shape<specified::HLineCommand::To> : SingleValueTuple<&specified::HLineCommand::To::Offset>
  {
  };

  template <>
  struct Shape<specified::HLineCommand> : SingleValueTuple<&specified::HLineCommand::ToBy>
  {
  };
}

/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
 * Copyright (C) 2025 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Values/Generic/ListOrNone.hpp"
#include "Krystal.Web/Css/Values/Generic/XAndY.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  // <text-shadow> = <color>? && [<length>{2} <length [0,∞]>?]
  // https://drafts.csswg.org/css-text-decor-3/#propdef-text-shadow
  struct SingleTextShadow
  {
    Markable<web::css::specified::Color> Color;
    SpaceSeparated<XAndY<Length<AllUnzoomed>>> Location;
    Markable<Length<NonNegativeUnzoomed>> Blur;

    KRYS_NODISCARD bool operator==(const SingleTextShadow &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const SingleTextShadow &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Color;
    }
    else if constexpr (I == 1)
    {
      return value.Location;
    }
    else if constexpr (I == 2)
    {
      return value.Blur;
    }
  }

  // <`text-shadow`> = none | <text-shadow>#
  // https://drafts.csswg.org/css-text-decor-3/#propdef-text-shadow
  using TextShadow = ListOrNone<CommaSeparated<SmallList<SingleTextShadow, 0>>>;
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::SingleTextShadow>
  {
    KRYS_NODISCARD Maybe<specified::SingleTextShadow> operator()(TokenRange &, PropertyParserState &,
                                                                 const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::SingleTextShadow> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::SingleTextShadow, 3)

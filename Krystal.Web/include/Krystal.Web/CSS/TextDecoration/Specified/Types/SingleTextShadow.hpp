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
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Web/CSS/Color/Specified/Color.hpp"
#include "Krystal.Web/CSS/Values/Generic/XAndY.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar <text-shadow> = <color>? && [ <length>{2} <length [0,∞]>? ]
  /// @see https://drafts.csswg.org/css-text-decor-3/#propdef-text-shadow
  // FIXME: css-text-decor-4 takes <shadow>, as box-shadow does: take its spread distance (not negative) and
  // inset.
  struct SingleTextShadow
  {
    Markable<specified::Color> Color;
    SpaceSeparated<XAndY<Length<All>>> Location;
    Markable<Length<NonNegative>> Blur;

    KRYS_NODISCARD bool operator==(const SingleTextShadow &) const noexcept = default;
  };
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

  template <>
  struct Shape<specified::SingleTextShadow>
      : TupleShape<&specified::SingleTextShadow::Color, &specified::SingleTextShadow::Location,
                   &specified::SingleTextShadow::Blur>
  {
  };
}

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
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Borders/Specified/BorderRadius.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::specified
{
  // <rect()> = rect( [ <length-percentage> | auto ]{4} [ round <'border-radius'> ]? )
  // https://drafts.csswg.org/css-shapes-1/#funcdef-basic-shape-rect
  struct RectShape
  {
    using Edge = Variant<LengthPercentage<>, keywords::Auto>;

    SpaceSeparated<RectEdges<Edge>> Edges;
    specified::BorderRadius Radii;

    KRYS_NODISCARD bool operator==(const RectShape &) const noexcept = default;
  };

  struct RectFunction : Function<keywords::Rect, RectShape>
  {
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const RectShape &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Edges;
    }
    else if constexpr (I == 1)
    {
      return value.Radii;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::RectShape>
  {
    KRYS_NODISCARD Maybe<specified::RectShape> operator()(TokenRange &, PropertyParserState &,
                                                          const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::RectShape>
  {
    void operator()(StringBuilder &builder, const specified::RectShape &value) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::RectShape, 2)

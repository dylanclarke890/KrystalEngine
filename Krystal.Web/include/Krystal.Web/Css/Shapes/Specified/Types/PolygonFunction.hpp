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
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/FillStroke/Specified/FillRule.hpp"
#include "Krystal.Web/Css/Shapes/ShapeSerialisation.hpp"
#include "Krystal.Web/Css/Values/Generic/XAndY.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar <polygon()> = polygon( <'fill-rule'>? [ round <length> ]? , [<length-percentage> <length-percentage>]# )
  /// @see https://drafts.csswg.org/css-shapes-1/#funcdef-basic-shape-polygon
  // FIXME: Add support the "round" clause.
  struct Polygon
  {
    using Vertex = SpaceSeparated<XAndY<LengthPercentage<>>>;
    using VerticesType = CommaSeparated<SmallList<Vertex, 0>>;

    Maybe<specified::FillRule> FillRule;
    VerticesType Vertices;

    KRYS_NODISCARD bool operator==(const Polygon &) const noexcept = default;
  };

  struct PolygonFunction : Function<keywords::Polygon, Polygon>
  {
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::Polygon>
  {
    KRYS_NODISCARD Maybe<specified::Polygon> operator()(TokenRange &, PropertyParserState &,
                                                        const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Shape<specified::Polygon> : TupleShape<&specified::Polygon::FillRule, &specified::Polygon::Vertices>
  {
  };
}

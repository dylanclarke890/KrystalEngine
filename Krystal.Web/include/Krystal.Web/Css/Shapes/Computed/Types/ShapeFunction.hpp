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

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/FillStroke/Computed/FillRule.hpp"
#include "Krystal.Web/Css/Shapes/Computed/Types/ShapeCommand.hpp"
#include "Krystal.Web/Css/Shapes/PathComputation.hpp"
#include "Krystal.Web/Css/Shapes/ShapeSerialisation.hpp"
#include "Krystal.Web/Css/Shapes/Specified/Types/ShapeFunction.hpp"
#include "Krystal.Web/Css/Shapes/WindRuleComputation.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Computed/Position.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::computed
{
  struct Path;

  // shape() = shape( <'fill-rule'>? from <position> , <shape-command># )
  // https://drafts.csswg.org/css-shapes-1/#funcdef-basic-shape-shape
  struct Shape
  {
    using CommandsType = CommaSeparated<SmallList<computed::ShapeCommand, 0>>;

    Maybe<computed::FillRule> FillRule;
    computed::Position StartingPoint;
    CommandsType Commands;

    KRYS_NODISCARD bool operator==(const computed::Shape &) const noexcept = default;
  };

  using ShapeFunction = FunctionNotation<KeywordId::Shape, computed::Shape>;
}

namespace krys::web::css::traits
{
  template <>
  struct Blend<computed::Shape>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::Shape &, const computed::Shape &) noexcept;

    KRYS_NODISCARD computed::Shape operator()(const computed::Shape &, const computed::Shape &,
                                              const BlendingContext &) noexcept;
  };

  template <>
  struct Shape<computed::Shape>
      : TupleShape<&computed::Shape::FillRule, &computed::Shape::StartingPoint, &computed::Shape::Commands>
  {
  };
}

namespace krys::web::css
{
  template <>
  struct PathComputation<computed::Shape>
  {
    KRYS_NODISCARD web::Path operator()(const computed::Shape &, const RectF &, ZoomFactor) noexcept;
  };

  template <>
  struct WindRuleComputation<computed::Shape>
  {
    KRYS_NODISCARD WindRule operator()(const computed::Shape &) noexcept;
  };

  /// @brief Whether the shape and path can be interpolated together, by
  /// https://drafts.csswg.org/css-shapes-2/#interpolating-shape.
  KRYS_NODISCARD bool CanBlendShapeWithPath(const computed::Shape &, const computed::Path &) noexcept;

  /// @brief A `shape()` made from @p path, or null if the path can't be parsed.
  KRYS_NODISCARD Maybe<computed::Shape> MakeShapeFromPath(const computed::Path &) noexcept;
}

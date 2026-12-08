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
#include "Krystal.Web/Css/Shapes/Computed/FillRule.hpp"
#include "Krystal.Web/Css/Shapes/PathComputation.hpp"
#include "Krystal.Web/Css/Shapes/ShapeSerialisation.hpp"
#include "Krystal.Web/Css/Shapes/Specified/PolygonFunction.hpp"
#include "Krystal.Web/Css/Shapes/WindRuleComputation.hpp"
#include "Krystal.Web/Css/Values/Computed/Number.hpp"
#include "Krystal.Web/Css/Values/Generic/FunctionNotation.hpp"
#include "Krystal.Web/Css/Values/Generic/XAndY.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

namespace krys::web::css::computed
{
  struct Polygon
  {
    using Vertex = css::SpaceSeparated<css::XAndY<css::computed::LengthPercentage<>>>;
    using VerticesType = css::CommaSeparated<SmallList<Vertex, 0>>;

    // FIXME: Add support the "round" clause.

    Maybe<css::computed::FillRule> FillRule;
    VerticesType Vertices;

    KRYS_NODISCARD bool operator==(const css::computed::Polygon &) const noexcept = default;
  };

  using PolygonFunction = css::FunctionNotation<css::ValueId::Polygon, css::computed::Polygon>;

  template <size_t I>
  const auto &get(const css::computed::Polygon &value)
  {
    if constexpr (!I)
    {
      return value.FillRule;
    }
    else if constexpr (I == 1)
    {
      return value.Vertices;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Blend<computed::Polygon>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::Polygon &, const computed::Polygon &) noexcept;

    KRYS_NODISCARD computed::Polygon operator()(const computed::Polygon &, const computed::Polygon &,
                                                const BlendingContext &) noexcept;
  };
}

namespace krys::web::style
{
  template <>
  struct PathComputation<css::computed::Polygon>
  {
    KRYS_NODISCARD web::Path operator()(const css::computed::Polygon &, const RectF &) noexcept;
  };

  template <>
  struct WindRuleComputation<css::computed::Polygon>
  {
    KRYS_NODISCARD WindRule operator()(const css::computed::Polygon &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::Polygon, 2)

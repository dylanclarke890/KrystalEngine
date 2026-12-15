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

#include "Krystal.Web/Css/Borders/Computed/BorderRadius.hpp"
#include "Krystal.Web/Css/Shapes/PathComputation.hpp"
#include "Krystal.Web/Css/Shapes/ShapeSerialisation.hpp"
#include "Krystal.Web/Css/Shapes/Specified/Types/InsetFunction.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web
{
  class Path;
}

namespace krys::web::css::computed
{
  struct Inset
  {
    using InsetsType = SpaceSeparated<Coalescing<RectEdges<computed::LengthPercentage<>>>>;

    InsetsType Insets;
    computed::BorderRadius Radii;

    KRYS_NODISCARD bool operator==(const computed::Inset &) const noexcept = default;
  };

  using InsetFunction = FunctionNotation<KeywordId::Inset, computed::Inset>;
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<computed::Inset> : TupleShape<&computed::Inset::Insets, &computed::Inset::Radii>
  {
  };
}

namespace krys::web::css
{
  template <>
  struct PathComputation<computed::Inset>
  {
    KRYS_NODISCARD web::Path operator()(const computed::Inset &, const RectF &, ZoomFactor) noexcept;
  };
}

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

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/Types/CircleFunction.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/Types/EllipseFunction.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/Types/InsetFunction.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/Types/PathFunction.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/Types/PolygonFunction.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/Types/RectFunction.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/Types/ShapeFunction.hpp"
#include "Krystal.Web/CSS/Shapes/Computed/Types/XywhFunction.hpp"
#include "Krystal.Web/CSS/Shapes/PathComputation.hpp"
#include "Krystal.Web/CSS/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/CSS/Shapes/WindRuleComputation.hpp"

namespace krys::web::css::computed
{
  // NOTE: This differs from specified::BasicShape in not having RectFunction and XywhFunction, which both
  // compute to InsetFunction.
  using BasicShape = Variant<computed::CircleFunction, computed::EllipseFunction, computed::InsetFunction,
                             computed::PathFunction, computed::PolygonFunction, computed::ShapeFunction>;

  template <typename T>
  concept ShapeWithCenterCoordinate =
    std::same_as<T, computed::CircleFunction> || std::same_as<T, computed::EllipseFunction>;
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::BasicShape>
  {
    KRYS_NODISCARD computed::BasicShape operator()(const specified::BasicShape &,
                                                   const ComputationContext &) noexcept;
  };

  template <>
  struct Serialise<computed::BasicShape>
  {
    void operator()(StringBuilder &, const computed::BasicShape &,
                    computed::PathConversion = computed::PathConversion::None) noexcept;
  };

  template <>
  struct Blend<computed::BasicShape>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::BasicShape &, const computed::BasicShape &) noexcept;

    KRYS_NODISCARD computed::BasicShape operator()(const computed::BasicShape &, const computed::BasicShape &,
                                                   const BlendingContext &) noexcept;
  };
}

namespace krys::web::css
{
  template <>
  struct PathComputation<computed::BasicShape>
  {
    KRYS_NODISCARD web::Path operator()(const computed::BasicShape &, const RectF &, ZoomFactor) noexcept;
  };

  template <>
  struct WindRuleComputation<computed::BasicShape>
  {
    KRYS_NODISCARD WindRule operator()(const computed::BasicShape &) noexcept;
  };
}

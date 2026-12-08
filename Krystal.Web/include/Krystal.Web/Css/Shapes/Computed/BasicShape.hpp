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
#include "Krystal.Web/Css/Shapes/Computed/CircleFunction.hpp"
#include "Krystal.Web/Css/Shapes/Computed/EllipseFunction.hpp"
#include "Krystal.Web/Css/Shapes/Computed/InsetFunction.hpp"
#include "Krystal.Web/Css/Shapes/Computed/PathFunction.hpp"
#include "Krystal.Web/Css/Shapes/Computed/PolygonFunction.hpp"
#include "Krystal.Web/Css/Shapes/Computed/RectFunction.hpp"
#include "Krystal.Web/Css/Shapes/Computed/ShapeFunction.hpp"
#include "Krystal.Web/Css/Shapes/Computed/XywhFunction.hpp"
#include "Krystal.Web/Css/Shapes/PathComputation.hpp"
#include "Krystal.Web/Css/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/Css/Shapes/WindRuleComputation.hpp"

namespace krys::web::css::computed
{
  // NOTE: This differs from specified::BasicShape in not having RectFunction and XywhFunction, which both
  // compute to InsetFunction.
  using BasicShape =
    Variant<css::computed::CircleFunction, css::computed::EllipseFunction, css::computed::InsetFunction,
            css::computed::PathFunction, css::computed::PolygonFunction, css::computed::ShapeFunction>;

  template <typename T>
  concept ShapeWithCenterCoordinate =
    std::same_as<T, css::computed::CircleFunction> || std::same_as<T, css::computed::EllipseFunction>;
}

namespace krys::web::css
{
  template <>
  struct ToComputed<computed::BasicShape>
  {
    KRYS_NODISCARD computed::BasicShape operator()(const specified::BasicShape &, const style::BuilderState &,
                                                   Maybe<float> zoom = 1.0f) noexcept;
  };

  template <>
  struct Serialiser<computed::BasicShape>
  {
    void operator()(StringBuilder &, const computed::BasicShape &, const RenderStyle &,
                    computed::PathConversion = computed::PathConversion::None) noexcept;
  };
}

namespace krys::web::style
{
  template <>
  struct PathComputation<css::computed::BasicShape>
  {
    KRYS_NODISCARD web::Path operator()(const css::computed::BasicShape &, const RectF &) noexcept;
  };

  template <>
  struct WindRuleComputation<css::computed::BasicShape>
  {
    KRYS_NODISCARD WindRule operator()(const css::computed::BasicShape &) noexcept;
  };

  template <>
  struct Blending<css::computed::BasicShape>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::BasicShape &,
                                        const css::computed::BasicShape &) noexcept;

    KRYS_NODISCARD static css::computed::BasicShape Blend(const css::computed::BasicShape &,
                                                          const css::computed::BasicShape &,
                                                          const BlendingContext &) noexcept;
  };
}

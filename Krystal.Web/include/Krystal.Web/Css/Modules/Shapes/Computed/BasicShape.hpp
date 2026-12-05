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
#include "Krystal.Web/Css/Modules/Shapes/Computed/CircleFunction.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Computed/EllipseFunction.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Computed/InsetFunction.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Computed/PathFunction.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Computed/PolygonFunction.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Computed/RectFunction.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Computed/ShapeFunction.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Computed/XywhFunction.hpp"
#include "Krystal.Web/Css/Modules/Shapes/PathComputation.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/Css/Modules/Shapes/WindRuleComputation.hpp"

namespace krys::web::css::computed
{
  // NOTE: This differs from css::BasicShape due to lack of RectFunction and XywhFunction, both of
  // which convert to InsetFunction during style conversion.
  using BasicShape =
    Variant<css::computed::CircleFunction, css::computed::EllipseFunction, css::computed::InsetFunction,
            css::computed::PathFunction, css::computed::PolygonFunction, css::computed::ShapeFunction>;

  template <typename T>
  concept ShapeWithCenterCoordinate =
    std::same_as<T, css::computed::CircleFunction> || std::same_as<T, css::computed::EllipseFunction>;

  // MARK: - Path

  // MARK: - Winding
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

  // MARK: - Conversion

  template <>
  struct ToCSS<css::computed::BasicShape>
  {
    KRYS_NODISCARD css::specified::BasicShape
      operator()(const css::computed::BasicShape &, const RenderStyle &,
                 css::computed::PathConversion = css::computed::PathConversion::None) noexcept;
  };

  template <>
  struct ToStyle<css::specified::BasicShape>
  {
    KRYS_NODISCARD css::computed::BasicShape
      operator()(const css::specified::BasicShape &, const BuilderState &, Maybe<float> zoom = 1.0f) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::BasicShape>
  {
    KRYS_NODISCARD Ref<css::Value>
      operator()(css::ValuePool &, const RenderStyle &, const css::computed::BasicShape &,
                 css::computed::PathConversion = css::computed::PathConversion::None) noexcept;
  };

  template <>
  struct CSSValueConversion<css::computed::BasicShape>
  {
    KRYS_NODISCARD css::computed::BasicShape operator()(BuilderState &, const css::Value &,
                                                        Maybe<float> zoom = 1.0f) noexcept;
  };

  // MARK: - Serialization

  template <>
  struct Serialiser<css::computed::BasicShape>
  {
    void operator()(StringBuilder &, const css::SerialisationContext &, const RenderStyle &,
                    const css::computed::BasicShape &,
                    css::computed::PathConversion = css::computed::PathConversion::None) noexcept;
  };

  // MARK: - Blending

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

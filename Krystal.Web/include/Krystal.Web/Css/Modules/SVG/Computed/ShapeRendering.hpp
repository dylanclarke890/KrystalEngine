/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/KeywordMappings.hpp"

namespace krys::web::css::computed
{
  /// @brief Which trade-off to make when rendering shapes.
  // <'shape-rendering'> = auto | optimizeSpeed | crispEdges | geometricPrecision
  // https://svgwg.org/svg2-draft/painting.html#ShapeRenderingProperty
  enum class ShapeRendering : uint8
  {
    Auto,
    OptimizeSpeed,
    CrispEdges,
    GeometricPrecision,
  };

  consteval ShapeRendering MaxEnumValue(ShapeRendering) noexcept
  {
    return ShapeRendering::GeometricPrecision;
  }
}

namespace krys::web
{
  KRYS_NODISCARD constexpr css::ValueId ToValueId(css::computed::ShapeRendering e) noexcept
  {
    switch (e)
    {
      case css::computed::ShapeRendering::Auto:          return css::ValueId::Auto;
      case css::computed::ShapeRendering::OptimizeSpeed: return css::ValueId::OptimizeSpeed;
      case css::computed::ShapeRendering::CrispEdges:
        return css::ValueId::Crispedges; // "crispedges", not "crisp-edges"
      case css::computed::ShapeRendering::GeometricPrecision: return css::ValueId::GeometricPrecision;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::ValueId::Invalid;
  }

  template <>
  KRYS_NODISCARD constexpr css::computed::ShapeRendering FromValueId(css::ValueId valueID) noexcept
  {
    switch (valueID)
    {
      case css::ValueId::Auto:          return css::computed::ShapeRendering::Auto;
      case css::ValueId::OptimizeSpeed: return css::computed::ShapeRendering::OptimizeSpeed;
      case css::ValueId::Crispedges: // "crispedges", not "crisp-edges"
        return css::computed::ShapeRendering::CrispEdges;
      case css::ValueId::GeometricPrecision: return css::computed::ShapeRendering::GeometricPrecision;
      default:                               break;
    }
    krys_debug_assert_msg(false, "Unexpected value");
    return css::computed::ShapeRendering::Auto;
  }
}

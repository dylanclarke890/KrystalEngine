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

#include "Krystal.Web/Css/Modules/SVG/Specified/SVGGlyphOrientation.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"

namespace krys::web::css::computed
{
  // <'glyph-orientation-horizontal'> = <angle>
  // NOTE: The value of the angle is restricted to 0, 90, 180, and 270 degrees.
  // https://www.w3.org/TR/SVG11/text.html#GlyphOrientationHorizontalProperty
  enum class SVGGlyphOrientationHorizontal : uint8
  {
    Degrees0,
    Degrees90,
    Degrees180,
    Degrees270,
  };
}

namespace krys::web::style
{
  // MARK: - Value Representation

  template <>
  struct ValueRepresentation<css::computed::SVGGlyphOrientationHorizontal>
  {
    template <typename... F>
    decltype(auto) operator()(css::computed::SVGGlyphOrientationHorizontal value, F &&...f)
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);
      switch (value)
      {
        case css::computed::SVGGlyphOrientationHorizontal::Degrees0:
          return visitor(css::computed::Angle<> {0});
        case css::computed::SVGGlyphOrientationHorizontal::Degrees90:
          return visitor(css::computed::Angle<> {90});
        case css::computed::SVGGlyphOrientationHorizontal::Degrees180:
          return visitor(css::computed::Angle<> {180});
        case css::computed::SVGGlyphOrientationHorizontal::Degrees270:
          return visitor(css::computed::Angle<> {270});
      }
      krys_unreachable();
    }
  };

  // MARK: - Conversion

  template <>
  struct SpecifiedConversion<css::computed::SVGGlyphOrientationHorizontal>
  {
    KRYS_NODISCARD css::computed::SVGGlyphOrientationHorizontal
      operator()(BuilderState &, const css::specified::SVGGlyphOrientationHorizontal &) noexcept;
  };
}

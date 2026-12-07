/*
 * Copyright (C) 2016-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/SVG/Specified/SVGGlyphOrientation.hpp"

namespace krys::web::css::specified
{
  struct SVGMarkerResource;
  struct SVGPaint;
  struct SVGPaintOrder;
  struct SVGPathData;
}

namespace krys::web::css
{
  class PropertyShorthand;
  struct PropertyParserResult;
  struct PropertyParserState;
  class TokenRange;
  class Value;

  namespace parse_property
  {
    // MARK: <'paint-order'> consuming
    // https://svgwg.org/svg2-draft/painting.html#PaintOrderProperty
    KRYS_NODISCARD Maybe<css::specified::SVGPaintOrder>
      ConsumePaintOrder(TokenRange &tokens, PropertyParserState &state) noexcept;

    // <'d'> = none | <path()>
    // https://svgwg.org/svg2-draft/paths.html#TheDProperty
    KRYS_NODISCARD Maybe<css::specified::SVGPathData> ConsumeD(TokenRange &tokens,
                                                               PropertyParserState &state) noexcept;

    // <'fill'>, <'stroke'> = <paint>
    // <paint> = none | <color> | <url> [ none | <color> ]?
    // https://svgwg.org/svg2-draft/painting.html#SpecifyingPaint
    KRYS_NODISCARD Maybe<css::specified::SVGPaint> ConsumeSVGPaint(TokenRange &tokens,
                                                                   PropertyParserState &state) noexcept;

    // <'marker-start'>, <'marker-mid'>, <'marker-end'> = none | <marker-ref>
    // https://svgwg.org/svg2-draft/painting.html#MarkerProperties
    KRYS_NODISCARD Maybe<css::specified::SVGMarkerResource>
      ConsumeSVGMarkerResource(TokenRange &tokens, PropertyParserState &state) noexcept;

    /// @brief Parses the `marker` shorthand into its longhands.
    // https://www.w3.org/TR/SVG/painting.html#MarkerProperty
    KRYS_NODISCARD bool ConsumeMarkerShorthand(TokenRange &tokens, PropertyParserState &state,
                                               const PropertyShorthand &shorthand,
                                               PropertyParserResult &result) noexcept;
  }
}

namespace krys::web::css::parse_property
{
  // <'glyph-orientation-horizontal'> = <angle>
  // https://www.w3.org/TR/SVG11/text.html#GlyphOrientationHorizontalProperty
  KRYS_NODISCARD Maybe<css::specified::SVGGlyphOrientationHorizontal>
    ConsumeGlyphOrientationHorizontal(TokenRange &tokens, PropertyParserState &state) noexcept;

  // <'glyph-orientation-vertical'> = auto | <angle>
  // https://www.w3.org/TR/SVG11/text.html#GlyphOrientationVerticalProperty
  KRYS_NODISCARD Maybe<css::specified::SVGGlyphOrientationVertical>
    ConsumeGlyphOrientationVertical(TokenRange &tokens, PropertyParserState &state) noexcept;
}

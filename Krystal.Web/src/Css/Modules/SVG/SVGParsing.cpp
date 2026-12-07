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

#include "Krystal.Web/Css/Modules/SVG/SVGParsing.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Modules/Shapes/ShapesParsing.hpp"
#include "Krystal.Web/Css/Modules/SVG/Specified/SVGGlyphOrientation.hpp"
#include "Krystal.Web/Css/Modules/SVG/Specified/SVGMarkerResource.hpp"
#include "Krystal.Web/Css/Modules/SVG/Specified/SVGPaint.hpp"
#include "Krystal.Web/Css/Modules/SVG/Specified/SVGPaintOrder.hpp"
#include "Krystal.Web/Css/Modules/SVG/Specified/SVGPathData.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Url.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Css/Values/ValueListBuilder.hpp"

namespace krys::web::css::parse_property
{
  /// @brief A paint's `<color>`; a hex colour is held as the colour it is, so it serialises as `rgb()`.
  KRYS_NODISCARD static Maybe<css::specified::Color> ConsumePaintColor(TokenRange &tokens,
                                                                       PropertyParserState &state) noexcept
  {
    auto color = ConsumeUnresolvedColor(tokens, state);
    if (color)
    {
      if (auto hex = color->Hex())
      {
        return css::specified::Color {css::specified::ResolvedColor {Colour {hex->Value}}};
      }
    }
    return color;
  }

  RefPtr<Value> ConsumeSVGPaint(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::SVGPaint;
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return TypedValue<SVGPaint>::Create(SVGPaint {keywords::None {}});
    }
    if (auto url = ConsumeUrlRaw(tokens, state, {}))
    {
      SVGPaint::UrlAndFallback paint {.Location = krys::move(*url)};
      if (ConsumeIdentRaw<ValueId::None>(tokens))
      {
        paint.Fallback = keywords::None {};
      }
      else if (auto fallback = ConsumePaintColor(tokens, state))
      {
        paint.Fallback = krys::move(*fallback);
      }
      return TypedValue<SVGPaint>::Create(SVGPaint {krys::move(paint)});
    }
    if (auto color = ConsumePaintColor(tokens, state))
    {
      return TypedValue<SVGPaint>::Create(SVGPaint {krys::move(*color)});
    }
    return nullptr;
  }

  RefPtr<Value> ConsumeSVGMarkerResource(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::SVGMarkerResource;
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return TypedValue<SVGMarkerResource>::Create(SVGMarkerResource {keywords::None {}});
    }
    if (auto url = ConsumeUrlRaw(tokens, state, {}))
    {
      return TypedValue<SVGMarkerResource>::Create(SVGMarkerResource {krys::move(*url)});
    }
    return nullptr;
  }

  RefPtr<Value> ConsumeD(TokenRange &tokens, PropertyParserState &) noexcept
  {
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return TypedValue<css::specified::SVGPathData>::Create(css::specified::SVGPathData {keywords::None {}});
    }
    if (auto path = ConsumePathFunction(tokens))
    {
      return TypedValue<css::specified::SVGPathData>::Create(css::specified::SVGPathData {krys::move(*path)});
    }
    return nullptr;
  }

  RefPtr<Value> ConsumePaintOrder(TokenRange &tokens, PropertyParserState &) noexcept
  {
    // <'paint-order'> = normal | [ fill || stroke || markers ]
    // https://svgwg.org/svg2-draft/painting.html#PaintOrderProperty
    using css::specified::SVGPaintOrder;
    if (ConsumeIdentRaw<ValueId::Normal>(tokens))
    {
      return TypedValue<SVGPaintOrder>::Create(SVGPaintOrder {keywords::Normal {}});
    }

    // The order matters, so the keywords are kept as given.
    SmallList<ValueId, 3uz> order;
    while (!tokens.IsAtEnd())
    {
      auto id = ConsumeIdentRaw<ValueId::Fill, ValueId::Stroke, ValueId::Markers>(tokens);
      if (!id)
      {
        return nullptr;
      }
      for (auto seen : order)
      {
        if (seen == *id)
        {
          return nullptr;
        }
      }
      order.push_back(*id);
    }
    if (order.empty())
    {
      return nullptr;
    }

    auto keyword = [](ValueId id) -> css::specified::PaintOrderKeyword
    {
      switch (id)
      {
        case ValueId::Fill:   return keywords::Fill {};
        case ValueId::Stroke: return keywords::Stroke {};
        default:              return keywords::Markers {};
      }
    };

    // The second is kept only when it isn't the one that follows the first by default.
    css::specified::SVGPaintOrderKeywords paintOrder {.First = keyword(order[0])};
    if (order.size() > 1uz
        && (order[0] == ValueId::Markers ? order[1] == ValueId::Stroke : order[1] == ValueId::Markers))
    {
      paintOrder.Second = keyword(order[1]);
    }
    return TypedValue<SVGPaintOrder>::Create(SVGPaintOrder {krys::move(paintOrder)});
  }

  bool ConsumeMarkerShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                              PropertyParserResult &result) noexcept
  {
    auto marker = PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::MarkerStart, state);
    if (!marker || !tokens.IsAtEnd())
    {
      return false;
    }

    Ref<Value> markerRef = krys::move(marker);

    result.AddPropertyForCurrentShorthand(state, PropertyId::MarkerStart, markerRef);
    result.AddPropertyForCurrentShorthand(state, PropertyId::MarkerMid, markerRef);
    result.AddPropertyForCurrentShorthand(state, PropertyId::MarkerEnd, krys::move(markerRef));

    return true;
  }
}

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumeGlyphOrientationHorizontal(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeTypedValueWithOptions<css::specified::SVGGlyphOrientationHorizontal>(
      tokens, state, {.UnitlessZeroAngle = AllowUnitlessZero::Yes});
  }

  RefPtr<Value> ConsumeGlyphOrientationVertical(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    return ConsumeTypedValueWithOptions<css::specified::SVGGlyphOrientationVertical>(
      tokens, state, {.UnitlessZeroAngle = AllowUnitlessZero::Yes});
  }
}

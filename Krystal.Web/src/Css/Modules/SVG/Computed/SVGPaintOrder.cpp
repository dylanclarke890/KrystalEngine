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

#include "Krystal.Web/Css/Modules/SVG/Computed/SVGPaintOrder.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/SVG/Specified/SVGPaintOrder.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::css::computed
{
  std::span<const PaintType, 3> SVGPaintOrder::PaintTypes() const noexcept
  {
    constexpr static std::array fillStrokeMarkers {PaintType::Fill, PaintType::Stroke, PaintType::Markers};
    constexpr static std::array fillMarkersStroke {PaintType::Fill, PaintType::Markers, PaintType::Stroke};
    constexpr static std::array strokeFillMarkers {PaintType::Stroke, PaintType::Fill, PaintType::Markers};
    constexpr static std::array strokeMarkersFill {PaintType::Stroke, PaintType::Markers, PaintType::Fill};
    constexpr static std::array markersFillStroke {PaintType::Markers, PaintType::Fill, PaintType::Stroke};
    constexpr static std::array markersStrokeFill {PaintType::Markers, PaintType::Stroke, PaintType::Fill};

    switch (_type)
    {
      case Type::Normal:
      case Type::FillStrokeMarkers: return fillStrokeMarkers;
      case Type::FillMarkersStroke: return fillMarkersStroke;
      case Type::StrokeFillMarkers: return strokeFillMarkers;
      case Type::StrokeMarkersFill: return strokeMarkersFill;
      case Type::MarkersFillStroke: return markersFillStroke;
      case Type::MarkersStrokeFill: return markersStrokeFill;
    };
    krys_unreachable();
  }
}

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::SVGPaintOrder
    CSSValueConversion<css::computed::SVGPaintOrder>::operator()(BuilderState &state,
                                                                 const css::Value &value) noexcept
  {
    using Computed = css::computed::SVGPaintOrder;
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::SVGPaintOrder>>(state, value);
    if (!typed)
    {
      return css::keywords::Normal {};
    }
    return krys::SwitchOn(
      typed->Get().Value, [](css::keywords::Normal) -> Computed { return css::keywords::Normal {}; },
      [](const css::specified::SVGPaintOrderKeywords &order) -> Computed
      {
        if (!order.Second)
        {
          return krys::SwitchOn(order.First, [](auto keyword) -> Computed { return keyword; });
        }
        // The second is the one that doesn't follow the first by default: markers after fill or stroke, and
        // stroke after markers.
        return krys::SwitchOn(
          order.First, [](css::keywords::Markers) -> Computed
          { return {css::keywords::Markers {}, css::keywords::Stroke {}}; },
          [](auto keyword) -> Computed { return {keyword, css::keywords::Markers {}}; });
      });
  }

  Ref<css::Value> CSSValueCreation<css::computed::SVGPaintOrder>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::SVGPaintOrder &value) noexcept
  {
    using css::specified::SVGPaintOrder;
    using css::specified::SVGPaintOrderKeywords;
    auto specified = value.SwitchOn(
      [](css::keywords::Normal) -> SVGPaintOrder { return {css::keywords::Normal {}}; },
      []<typename K, typename L>(const css::SpaceSeparatedTuple<K, L> &) -> SVGPaintOrder
      { return {SVGPaintOrderKeywords {.First = K {}, .Second = css::specified::PaintOrderKeyword {L {}}}}; },
      [](auto keyword) -> SVGPaintOrder { return {SVGPaintOrderKeywords {.First = keyword}}; });
    return css::TypedValue<SVGPaintOrder>::Create(krys::move(specified));
  }
}

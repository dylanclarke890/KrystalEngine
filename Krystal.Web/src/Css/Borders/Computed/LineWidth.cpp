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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Borders/Computed/LineWidth.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Web/Css/Borders/Specified/LineWidth.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberSerialisation.hpp"

namespace krys::web::css
{
  FloatBoxExtent
    Evaluation<computed::LineWidthBox, FloatBoxExtent>::operator()(const computed::LineWidthBox &value,
                                                                   ZoomNeeded zoom) noexcept
  {
    return {
      Evaluate<float>(value->Top(), zoom),
      Evaluate<float>(value->Right(), zoom),
      Evaluate<float>(value->Bottom(), zoom),
      Evaluate<float>(value->Left(), zoom),
    };
  }

  LayoutBoxExtent
    Evaluation<computed::LineWidthBox, LayoutBoxExtent>::operator()(const computed::LineWidthBox &value,
                                                                    ZoomNeeded zoom) noexcept
  {
    return {
      Evaluate<LayoutUnit>(value->Top(), zoom),
      Evaluate<LayoutUnit>(value->Right(), zoom),
      Evaluate<LayoutUnit>(value->Bottom(), zoom),
      Evaluate<LayoutUnit>(value->Left(), zoom),
    };
  }
}

namespace krys::web::css::traits
{
  computed::LineWidth ToComputed<computed::LineWidth>::operator()(const specified::LineWidth &value,
                                                                  const StyleBuilderState &state) noexcept
  {
    auto zoom = state.Style().UsedZoom();
    auto deviceScaleFactor = state.Style().DeviceScaleFactor();
    auto fromKeyword = [&](float width) -> computed::LineWidth
    {
      return computed::LineWidth::Length {FloorToDevicePixel(width * zoom, deviceScaleFactor)};
    };

    return krys::SwitchOn(
      value, [&](keywords::Thin) { return fromKeyword(1.0f); },
      [&](keywords::Medium) { return fromKeyword(3.0f); }, [&](keywords::Thick) { return fromKeyword(5.0f); },
      [&](const auto &number) -> computed::LineWidth
      {
        specified::Length<NonNegative> length {number};
        const auto &conversionData = state.CssToLengthConversionData();
        auto result = css::ToComputed(length, conversionData).UnresolvedValue();

        // Any original result that was >= 1 should not be allowed to fall below 1. This keeps border lines
        // from vanishing.
        if (zoom < 1.0f && result < 1.0f
            && css::ToComputed(length, conversionData.CopyWithAdjustedZoom(1.0f)).UnresolvedValue() >= 1.0f)
        {
          return computed::LineWidth::Length {1.0f};
        }

        if (auto minimumLineWidth = 1.0f / deviceScaleFactor; result > 0.0f && result < minimumLineWidth)
        {
          return computed::LineWidth::Length {minimumLineWidth};
        }

        return computed::LineWidth::Length {FloorToDevicePixel(result, deviceScaleFactor)};
      });
  }
}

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

#include "Krystal.Web/CSS/Borders/Computed/LineWidth.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"

#include "Krystal.Web/CSS/Borders/Specified/LineWidth.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"

namespace krys::web::css
{
  float SnapAsBorderWidth(float length, float deviceScaleFactor) noexcept
  {
    // 1. Assert: len is non-negative.
    krys_debug_assert(length >= 0);

    // 2. If len is an integer number of device pixels, do nothing.
    auto devicePixels = length * deviceScaleFactor;
    if (devicePixels == std::floor(devicePixels))
    {
      return length;
    }

    // 3. If len is greater than zero, but less than 1 device pixel, round len up to 1 device pixel.
    if (devicePixels < 1)
    {
      return 1 / deviceScaleFactor;
    }

    // 4. If len is greater than 1 device pixel, round it down to the nearest integer number of device pixels.
    return std::floor(devicePixels) / deviceScaleFactor;
  }

  float UsedLineWidth(const computed::LineWidth &value, ZoomFactor zoom) noexcept
  {
    return SnapAsBorderWidth(value.Value.UnresolvedValue() * zoom.Value, zoom.DeviceScaleFactor);
  }

  namespace traits
  {
    FloatBoxExtent
      ToUsed<computed::LineWidthBox, FloatBoxExtent>::operator()(const computed::LineWidthBox &value,
                                                                 ZoomFactor zoom) noexcept
    {
      return {
        css::ToUsed<float>(value->Top(), zoom),
        css::ToUsed<float>(value->Right(), zoom),
        css::ToUsed<float>(value->Bottom(), zoom),
        css::ToUsed<float>(value->Left(), zoom),
      };
    }

    LayoutBoxExtent
      ToUsed<computed::LineWidthBox, LayoutBoxExtent>::operator()(const computed::LineWidthBox &value,
                                                                  ZoomFactor zoom) noexcept
    {
      return {
        css::ToUsed<LayoutUnit>(value->Top(), zoom),
        css::ToUsed<LayoutUnit>(value->Right(), zoom),
        css::ToUsed<LayoutUnit>(value->Bottom(), zoom),
        css::ToUsed<LayoutUnit>(value->Left(), zoom),
      };
    }
  }
}

namespace krys::web::css::traits
{
  computed::LineWidth ToComputed<computed::LineWidth>::operator()(const specified::LineWidth &value,
                                                                  const ComputationContext &context) noexcept
  {
    // Not snapped: `UsedLineWidth` snaps the zoomed width.
    return krys::SwitchOn(
      value, [](keywords::Thin keyword) -> computed::LineWidth { return keyword; },
      [](keywords::Medium keyword) -> computed::LineWidth { return keyword; },
      [](keywords::Thick keyword) -> computed::LineWidth { return keyword; },
      [&](const auto &number) -> computed::LineWidth
      {
        specified::Length<NonNegative> length {number};
        return css::ToComputed(length, context.ToLengthConversionData());
      });
  }

  void Serialise<computed::LineWidth>::operator()(StringBuilder &builder, const computed::LineWidth &value,
                                                  const ComputedStyle &style) noexcept
  {
    auto zoom = style.UsedZoomForLength();
    css::Serialise(builder, computed::LineWidth::Length {UsedLineWidth(value, zoom) / zoom.Value});
  }
}

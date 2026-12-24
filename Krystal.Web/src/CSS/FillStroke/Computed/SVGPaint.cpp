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

#include "Krystal.Web/CSS/FillStroke/Computed/SVGPaint.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/FillStroke/Specified/SVGPaint.hpp"
#include "Krystal.Web/CSS/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD bool ContainsCurrentColor(const SVGPaint &paint) noexcept
  {
    if (auto color = paint.TryAnyColor())
    {
      return color->ContainsCurrentColor();
    }
    return false;
  }
}

namespace krys::web::css::traits
{
  computed::SVGPaint ToComputed<computed::SVGPaint>::operator()(const specified::SVGPaint &value,
                                                                ComputationContext &context) noexcept
  {
    auto toColor = [&](const specified::Color &color) -> computed::Color
    {
      if (color.Keyword() == specified::KeywordColor {KeywordId::Currentcolor})
      {
        context.Style().SetDisallowsInheritanceFastPath();
        return computed::Color::GetCurrentColor();
      }
      return css::ToComputed<computed::Color>(color, context);
    };

    return krys::SwitchOn(
      value, [](const keywords::None &keyword) -> computed::SVGPaint { return keyword; },
      [](const keywords::ContextFill &keyword) -> computed::SVGPaint { return keyword; },
      [](const keywords::ContextStroke &keyword) -> computed::SVGPaint { return keyword; },
      [&](const specified::Color &color) -> computed::SVGPaint { return toColor(color); },
      [&](const specified::SVGPaint::UrlAndFallback &paint) -> computed::SVGPaint
      {
        auto url = css::ToComputed<computed::Url>(paint.Location(), context);
        if (!paint.Fallback())
        {
          return url;
        }
        return krys::SwitchOn(
          *paint.Fallback(), [&](const keywords::None &keyword) -> computed::SVGPaint
          { return computed::SVGPaint::UrlNone {url, keyword}; },
          [&](const specified::Color &color) -> computed::SVGPaint
          { return computed::SVGPaint::UrlColor {url, toColor(color)}; });
      });
  }

  bool Blend<computed::SVGPaint>::Equals(const computed::SVGPaint &a, const computed::SVGPaint &b,
                                         const lerp::Context &context) noexcept
  {
    if (!a.HasSameType(b))
    {
      return false;
    }

    // We only support animations between SVGPaints that are pure Color values.
    // For everything else we must return true for this method, otherwise
    // we will try to animate between values forever.

    if (a.IsColor())
    {
      return EqualsForBlending(a.ColorDisregardingType(), b.ColorDisregardingType(), context);
    }

    return true;
  }

  bool Blend<computed::SVGPaint>::CanBlend(const computed::SVGPaint &a, const computed::SVGPaint &b) noexcept
  {
    if (!a.IsColor() || !b.IsColor())
    {
      return false;
    }
    return css::CanBlend(a.ColorDisregardingType(), b.ColorDisregardingType());
  }

  computed::SVGPaint Blend<computed::SVGPaint>::operator()(const computed::SVGPaint &a,
                                                           const computed::SVGPaint &b,
                                                           const lerp::Context &context) noexcept
  {
    return css::Blend(a.ColorDisregardingType(), b.ColorDisregardingType(), context);
  }
}

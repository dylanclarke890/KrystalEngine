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

#include "Krystal.Web/Css/SVG/Computed/SVGPaint.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/SVG/Specified/SVGPaint.hpp"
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

namespace krys::web::style
{
  bool Blending<css::computed::SVGPaint>::Equals(const css::computed::SVGPaint &a,
                                                 const css::computed::SVGPaint &b, const RenderStyle &aStyle,
                                                 const RenderStyle &bStyle) noexcept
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
      return EqualsForBlending(a.ColorDisregardingType(), b.ColorDisregardingType(), aStyle, bStyle);
    }

    return true;
  }

  bool Blending<css::computed::SVGPaint>::CanBlend(const css::computed::SVGPaint &a,
                                                   const css::computed::SVGPaint &b) noexcept
  {
    if (!a.IsColor() || !b.IsColor())
    {
      return false;
    }
    return style::CanBlend(a.ColorDisregardingType(), b.ColorDisregardingType());
  }

  css::computed::SVGPaint Blending<css::computed::SVGPaint>::Blend(const css::computed::SVGPaint &a,
                                                                   const css::computed::SVGPaint &b,
                                                                   const RenderStyle &aStyle,
                                                                   const RenderStyle &bStyle,
                                                                   const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }
    return style::Blend(a.ColorDisregardingType(), b.ColorDisregardingType(), aStyle, bStyle, context);
  }
}

namespace krys::web::css
{
  computed::SVGPaint ToComputed<computed::SVGPaint>::operator()(const specified::SVGPaint &value,
                                                                style::BuilderState &state) noexcept
  {
    auto toColor = [&](const specified::Color &color) -> computed::Color
    {
      if (color.Keyword() == specified::KeywordColor {ValueId::Currentcolor})
      {
        state.Style().SetDisallowsFastPathInheritance();
        return computed::Color::GetCurrentColor();
      }
      return ConvertToComputed<computed::Color>(color, state);
    };

    return krys::SwitchOn(
      value.Value, [](const keywords::None &keyword) -> computed::SVGPaint { return keyword; },
      [&](const specified::Color &color) -> computed::SVGPaint { return toColor(color); },
      [&](const specified::SVGPaint::UrlAndFallback &paint) -> computed::SVGPaint
      {
        auto url = ConvertToComputed<computed::Url>(paint.Location, state);
        if (!paint.Fallback)
        {
          return url;
        }
        return krys::SwitchOn(
          *paint.Fallback, [&](const keywords::None &keyword) -> computed::SVGPaint
          { return computed::SVGPaint::UrlNone {url, keyword}; },
          [&](const specified::Color &color) -> computed::SVGPaint
          { return computed::SVGPaint::UrlColor {url, toColor(color)}; });
      });
  }
}

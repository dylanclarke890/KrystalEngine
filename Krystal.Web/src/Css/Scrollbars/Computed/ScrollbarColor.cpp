/*
 * Copyright (C) 2023 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Scrollbars/Computed/ScrollbarColor.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Scrollbars/Specified/ScrollbarColor.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"

namespace krys::web::style
{
  bool Blending<css::computed::ScrollbarColor>::Equals(const css::computed::ScrollbarColor &a,
                                                       const css::computed::ScrollbarColor &b,
                                                       const RenderStyle &aStyle,
                                                       const RenderStyle &bStyle) noexcept
  {
    bool aAuto = a.IsAuto();
    bool bAuto = b.IsAuto();

    if (aAuto || bAuto)
    {
      return aAuto == bAuto;
    }

    return style::EqualsForBlending(a.TryValue()->Thumb, b.TryValue()->Thumb, aStyle, bStyle)
           && style::EqualsForBlending(a.TryValue()->Track, b.TryValue()->Track, aStyle, bStyle);
  }

  bool Blending<css::computed::ScrollbarColor>::CanBlend(const css::computed::ScrollbarColor &a,
                                                         const css::computed::ScrollbarColor &b) noexcept
  {
    return !a.IsAuto() && !b.IsAuto() && style::CanBlend(a.TryValue()->Thumb, b.TryValue()->Thumb)
           && style::CanBlend(a.TryValue()->Track, b.TryValue()->Track);
  }

  css::computed::ScrollbarColor Blending<css::computed::ScrollbarColor>::Blend(
    const css::computed::ScrollbarColor &a, const css::computed::ScrollbarColor &b, const RenderStyle &aStyle,
    const RenderStyle &bStyle, const BlendingContext &context) noexcept
  {
    if (!style::CanBlend(a, b))
    {
      krys_debug_assert(!context.Progress || context.Progress == 1.0);
      return context.Progress ? b : a;
    }

    return css::computed::ScrollbarColor::Parts {
      .Thumb = style::Blend(a.TryValue()->Thumb, b.TryValue()->Thumb, aStyle, bStyle, context),
      .Track = style::Blend(a.TryValue()->Track, b.TryValue()->Track, aStyle, bStyle, context),
    };
  }
}

namespace krys::web::css
{
  computed::ScrollbarColor
    ToComputed<computed::ScrollbarColor>::operator()(const specified::ScrollbarColor &value,
                                                     const style::BuilderState &state) noexcept
  {
    return krys::SwitchOn(
      value.Value, [](keywords::Auto) -> computed::ScrollbarColor { return keywords::Auto {}; },
      [&](const specified::ScrollbarColorParts &parts) -> computed::ScrollbarColor
      {
        return computed::ScrollbarColor::Parts {
          .Thumb = ConvertToComputed<computed::Color>(parts.Thumb, state),
          .Track = ConvertToComputed<computed::Color>(parts.Track, state),
        };
      });
  }
}

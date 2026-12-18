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

#include "Krystal.Web/CSS/Scrollbars/Computed/ScrollbarColor.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Scrollbars/Specified/ScrollbarColor.hpp"
#include "Krystal.Web/CSS/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::traits
{
  computed::ScrollbarColor
    ToComputed<computed::ScrollbarColor>::operator()(const specified::ScrollbarColor &value,
                                                     const ComputationContext &context) noexcept
  {
    return krys::SwitchOn(
      value, [](keywords::Auto) -> computed::ScrollbarColor { return keywords::Auto {}; },
      [&](const specified::ScrollbarColorParts &parts) -> computed::ScrollbarColor
      {
        return computed::ScrollbarColor::Parts {
          .Thumb = css::ToComputed<computed::Color>(parts.Thumb(), context),
          .Track = css::ToComputed<computed::Color>(parts.Track(), context),
        };
      });
  }

  bool Blend<computed::ScrollbarColor>::Equals(const computed::ScrollbarColor &a,
                                               const computed::ScrollbarColor &b,
                                               const lerp::Context &context) noexcept
  {
    bool aAuto = a.IsAuto();
    bool bAuto = b.IsAuto();

    if (aAuto || bAuto)
    {
      return aAuto == bAuto;
    }

    return css::EqualsForBlending(a.TryValue()->Thumb, b.TryValue()->Thumb, context)
           && css::EqualsForBlending(a.TryValue()->Track, b.TryValue()->Track, context);
  }

  bool Blend<computed::ScrollbarColor>::CanBlend(const computed::ScrollbarColor &a,
                                                 const computed::ScrollbarColor &b) noexcept
  {
    return !a.IsAuto() && !b.IsAuto() && css::CanBlend(a.TryValue()->Thumb, b.TryValue()->Thumb)
           && css::CanBlend(a.TryValue()->Track, b.TryValue()->Track);
  }

  computed::ScrollbarColor Blend<computed::ScrollbarColor>::operator()(const computed::ScrollbarColor &a,
                                                                       const computed::ScrollbarColor &b,
                                                                       const lerp::Context &context) noexcept
  {
    if (!css::CanBlend(a, b))
    {
      krys_debug_assert(!context.Progress || context.Progress == 1.0);
      return context.Progress ? b : a;
    }

    return computed::ScrollbarColor::Parts {
      .Thumb = css::Blend(a.TryValue()->Thumb, b.TryValue()->Thumb, context),
      .Track = css::Blend(a.TryValue()->Track, b.TryValue()->Track, context),
    };
  }
}

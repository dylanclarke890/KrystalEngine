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

#include "Krystal.Web/CSS/Text/Computed/TabSize.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Text/Specified/TabSize.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include "Krystal.Web/Graphics/TextRuns/TabSize.hpp"

namespace krys::web::css
{
  using namespace literals;

  web::TabSize ToPlatform<computed::TabSize>::operator()(const computed::TabSize &value,
                                                         ZoomFactor zoom) noexcept
  {
    return krys::SwitchOn(
      value, [](const computed::TabSize::Spaces &spaces) { return web::TabSize::Spaces(spaces.Value); },
      [&](const computed::TabSize::Length &length)
      { return web::TabSize::Pixels(css::ToUsed<float>(length, zoom)); });
  }

  Maybe<web::TabSize> UsedTabSize(const computed::TabSize &tabSize, bool collapseWhiteSpace,
                                  ZoomFactor zoom) noexcept
  {
    if (collapseWhiteSpace)
    {
      return null;
    }
    return ToPlatform<computed::TabSize> {}(tabSize, zoom);
  }
}

namespace krys::web::css::traits
{
  computed::TabSize ToComputed<computed::TabSize>::operator()(const specified::TabSize &value,
                                                              const ComputationContext &context) noexcept
  {
    return krys::SwitchOn(
      value, [&](const computed::TabSize::Spaces::CSS &spaces) -> computed::TabSize
      { return css::ToComputed<computed::TabSize::Spaces>(spaces, context); },
      [&](const computed::TabSize::Length::CSS &length) -> computed::TabSize
      { return css::ToComputed<computed::TabSize::Length>(length, context); });
  }

  bool Blend<computed::TabSize>::CanBlend(const computed::TabSize &a, const computed::TabSize &b) noexcept
  {
    return a.HasSameType(b);
  }

  computed::TabSize Blend<computed::TabSize>::operator()(const computed::TabSize &a,
                                                         const computed::TabSize &b,
                                                         const BlendingContext &context) noexcept
  {
    krys_debug_assert(CanBlend(a, b));
    if (a.IsSpaces())
    {
      krys_debug_assert(b.IsSpaces());
      return css::Blend(std::get<computed::TabSize::Spaces>(a._value),
                        std::get<computed::TabSize::Spaces>(b._value), context);
    }

    krys_debug_assert(a.IsLength());
    krys_debug_assert(b.IsLength());
    return css::Blend(std::get<computed::TabSize::Length>(a._value),
                      std::get<computed::TabSize::Length>(b._value), context);
  }
}

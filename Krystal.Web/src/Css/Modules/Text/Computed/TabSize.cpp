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

#include "Krystal.Web/Css/Modules/Text/Computed/TabSize.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Text/Specified/TabSize.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Graphics/TextRuns/TabSize.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  using namespace css::literals;

  css::computed::TabSize
    CSSValueConversion<css::computed::TabSize>::operator()(BuilderState &state,
                                                           const css::Value &value) noexcept
  {
    auto specified = css::SpecifiedFrom<css::specified::TabSize>(value);
    if (!specified)
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return 8_css_number;
    }

    return krys::SwitchOn(*specified, [&](const auto &size) -> css::computed::TabSize
                          { return ConvertToStyle(size, state); });
  }

  // MARK: - Blending
  bool Blending<css::computed::TabSize>::CanBlend(const css::computed::TabSize &a,
                                                  const css::computed::TabSize &b) noexcept
  {
    return a.HasSameType(b);
  }

  css::computed::TabSize Blending<css::computed::TabSize>::Blend(const css::computed::TabSize &a,
                                                                 const css::computed::TabSize &b,
                                                                 const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    krys_debug_assert(CanBlend(a, b));
    if (a.IsSpaces())
    {
      krys_debug_assert(b.IsSpaces());
      return style::Blend(std::get<css::computed::TabSize::Spaces>(a._value),
                          std::get<css::computed::TabSize::Spaces>(b._value), context);
    }

    krys_debug_assert(a.IsLength());
    krys_debug_assert(b.IsLength());
    return style::Blend(std::get<css::computed::TabSize::Length>(a._value),
                        std::get<css::computed::TabSize::Length>(b._value), context);
  }

  // MARK: - Platform
  web::TabSize ToPlatform<css::computed::TabSize>::operator()(const css::computed::TabSize &value) noexcept
  {
    return krys::SwitchOn(
      value, [](const css::computed::TabSize::Spaces &spaces) { return web::TabSize::Spaces(spaces.Value); },
      [](const css::computed::TabSize::Length &length)
      { return web::TabSize::Pixels(Evaluate<float>(length, ZoomNeeded {})); });
  }

  Maybe<web::TabSize> UsedTabSize(const css::computed::TabSize &tabSize, bool collapseWhiteSpace) noexcept
  {
    if (collapseWhiteSpace)
    {
      return null;
    }
    return ToPlatform<css::computed::TabSize> {}(tabSize);
  }
}

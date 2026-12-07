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

#include "Krystal.Web/Css/Modules/CSS2/Computed/ZIndex.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/CSS2/Specified/ZIndex.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::style
{
  // MARK: - Conversion

  css::computed::ZIndex
    CSSValueConversion<css::computed::ZIndex>::operator()(BuilderState &state,
                                                          const css::Value &value) noexcept
  {
    auto specified = css::SpecifiedFrom<css::specified::ZIndex>(value);
    if (!specified)
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::Auto {};
    }

    return krys::SwitchOn(
      *specified, [](css::keywords::Auto keyword) -> css::computed::ZIndex { return keyword; },
      [&](const auto &integer) -> css::computed::ZIndex
      { return ConvertToStyle(css::specified::Integer<> {integer}, state); });
  }

  // MARK: - Blending

  bool Blending<css::computed::ZIndex>::CanBlend(const css::computed::ZIndex &a,
                                                 const css::computed::ZIndex &b) noexcept
  {
    return !a.IsAuto() && !b.IsAuto();
  }

  css::computed::ZIndex Blending<css::computed::ZIndex>::Blend(const css::computed::ZIndex &a,
                                                               const css::computed::ZIndex &b,
                                                               const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    krys_debug_assert(!a.IsAuto());
    krys_debug_assert(!b.IsAuto());
    return {krys::web::style::Blend(*a.TryValue(), *b.TryValue(), context)};
  }
}

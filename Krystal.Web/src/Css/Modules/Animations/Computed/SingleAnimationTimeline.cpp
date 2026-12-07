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

#include "Krystal.Web/Css/Modules/Animations/Computed/SingleAnimationTimeline.hpp"

#include "Krystal.Web/Css/Modules/Animations/Specified/SingleAnimationTimeline.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValueMappings.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::SingleAnimationTimeline
    CSSValueConversion<css::computed::SingleAnimationTimeline>::operator()(BuilderState &state,
                                                                           const css::Value &value) noexcept
  {
    using Computed = css::computed::SingleAnimationTimeline;
    const auto *typed =
      RequiredDowncast<css::TypedValue<css::specified::SingleAnimationTimeline>>(state, value);
    if (!typed)
    {
      return css::keywords::Auto {};
    }
    return krys::SwitchOn(
      typed->Get().Value, [](css::keywords::Auto keyword) -> Computed { return keyword; },
      [](css::keywords::None keyword) -> Computed { return keyword; },
      [](const css::CustomIdentifier &name) -> Computed { return css::CustomIdentifier {name}; },
      [](const css::specified::ScrollFunction &scroll) -> Computed
      { return ToComputedScrollFunction(scroll); }, [&](const css::specified::ViewFunction &view) -> Computed
      { return ToComputedViewFunction(view, state); });
  }
}

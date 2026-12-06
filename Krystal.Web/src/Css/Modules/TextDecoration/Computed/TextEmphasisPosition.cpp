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

#include "Krystal.Web/Css/Modules/TextDecoration/Computed/TextEmphasisPosition.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/TextDecoration/Specified/TextEmphasisPosition.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::TextEmphasisPosition
    CSSValueConversion<css::computed::TextEmphasisPosition>::operator()(BuilderState &state,
                                                                        const css::Value &value) noexcept
  {
    using css::computed::TextEmphasisPositionValue;
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::TextEmphasisPosition>>(state, value);
    if (!typed)
    {
      return {TextEmphasisPositionValue::Over, TextEmphasisPositionValue::Right};
    }
    const auto &position = typed->Get();
    auto vertical = krys::SwitchOn(
      position.Vertical, [](css::keywords::Over) { return TextEmphasisPositionValue::Over; },
      [](css::keywords::Under) { return TextEmphasisPositionValue::Under; });
    auto horizontal = TextEmphasisPositionValue::Right;
    if (position.Horizontal && krys::HoldsAlternative<css::keywords::Left>(*position.Horizontal))
    {
      horizontal = TextEmphasisPositionValue::Left;
    }
    return {vertical, horizontal};
  }

  Ref<css::Value> CSSValueCreation<css::computed::TextEmphasisPosition>::operator()(
    css::ValuePool &, const RenderStyle &, const css::computed::TextEmphasisPosition &value) noexcept
  {
    using css::computed::TextEmphasisPositionValue;
    // The side is left out when it's the default, right.
    css::specified::TextEmphasisPosition position {.Vertical = css::keywords::Over {}};
    if (value.Contains(TextEmphasisPositionValue::Under))
    {
      position.Vertical = css::keywords::Under {};
    }
    if (value.Contains(TextEmphasisPositionValue::Left))
    {
      position.Horizontal = css::keywords::Left {};
    }
    return css::TypedValue<css::specified::TextEmphasisPosition>::Create(krys::move(position));
  }
}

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

#include "Krystal.Web/Css/Modules/PointerEvents/Computed/TouchAction.hpp"

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/PointerEvents/Specified/TouchAction.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::TouchAction
    CSSValueConversion<css::computed::TouchAction>::operator()(BuilderState &state,
                                                               const css::Value &value) noexcept
  {
    using css::computed::TouchActionValue;
    const auto *typed = RequiredDowncast<css::TypedValue<css::specified::TouchAction>>(state, value);
    if (!typed)
    {
      return css::keywords::Auto {};
    }
    return krys::SwitchOn(
      typed->Get().Value,
      [](const css::specified::TouchActionKeywords &combination) -> css::computed::TouchAction
      {
        css::computed::TouchActionValueEnumSet result;
        if (combination.PanX)
        {
          result.Value.Add(TouchActionValue::PanX);
        }
        if (combination.PanY)
        {
          result.Value.Add(TouchActionValue::PanY);
        }
        if (combination.PinchZoom)
        {
          result.Value.Add(TouchActionValue::PinchZoom);
        }
        return krys::move(result);
      },
      [](auto keyword) -> css::computed::TouchAction { return keyword; });
  }

  Ref<css::Value>
    CSSValueCreation<css::computed::TouchAction>::operator()(css::ValuePool &, const RenderStyle &,
                                                             const css::computed::TouchAction &value) noexcept
  {
    using css::computed::TouchActionValue;
    using css::specified::TouchAction;
    auto specified = value.SwitchOn(
      [](const css::computed::TouchActionValueEnumSet &set) -> TouchAction
      {
        css::specified::TouchActionKeywords combination;
        if (set.contains(TouchActionValue::PanX))
        {
          combination.PanX = css::keywords::PanX {};
        }
        if (set.contains(TouchActionValue::PanY))
        {
          combination.PanY = css::keywords::PanY {};
        }
        if (set.contains(TouchActionValue::PinchZoom))
        {
          combination.PinchZoom = css::keywords::PinchZoom {};
        }
        return {krys::move(combination)};
      },
      [](auto keyword) -> TouchAction { return {keyword}; });
    return css::TypedValue<TouchAction>::Create(krys::move(specified));
  }

  // MARK: - Platform
  EnumSet<web::TouchAction>
    ToPlatform<css::computed::TouchAction>::operator()(const css::computed::TouchAction &value) noexcept
  {
    return krys::SwitchOn(
      value, [](const css::keywords::Auto &) -> EnumSet<web::TouchAction> { return web::TouchAction::Auto; },
      [](const css::keywords::None &) -> EnumSet<web::TouchAction> { return web::TouchAction::None; },
      [](const css::keywords::Manipulation &) -> EnumSet<web::TouchAction>
      { return web::TouchAction::Manipulation; },
      [](const css::computed::TouchActionValueEnumSet &set) -> EnumSet<web::TouchAction>
      {
        EnumSet<web::TouchAction> result;
        for (auto action : set)
        {
          switch (action)
          {
            case css::computed::TouchActionValue::PanX:      result.Add(web::TouchAction::PanX); break;
            case css::computed::TouchActionValue::PanY:      result.Add(web::TouchAction::PanY); break;
            case css::computed::TouchActionValue::PinchZoom: result.Add(web::TouchAction::PinchZoom); break;
          }
        }
        return result;
      });
  }
}

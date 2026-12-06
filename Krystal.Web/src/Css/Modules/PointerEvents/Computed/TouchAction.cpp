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
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::style
{
  css::computed::TouchAction
    CSSValueConversion<css::computed::TouchAction>::operator()(BuilderState &state,
                                                               const css::Value &value) noexcept
  {
    if (auto *primitiveValue = DynamicDowncast<css::PrimitiveValue>(value))
    {
      switch (primitiveValue->ValueId())
      {
        case css::ValueId::Auto:         return css::keywords::Auto {};
        case css::ValueId::None:         return css::keywords::None {};
        case css::ValueId::Manipulation: return css::keywords::Manipulation {};
        case css::ValueId::PanX:         return css::computed::TouchActionValue::PanX;
        case css::ValueId::PanY:         return css::computed::TouchActionValue::PanY;
        case css::ValueId::PinchZoom:    return css::computed::TouchActionValue::PinchZoom;
        default:                         state.SetCurrentPropertyInvalidAtComputedValueTime(); return css::keywords::Auto {};
      }
    }

    auto list = RequiredListDowncast<css::ValueList, css::PrimitiveValue>(state, value);
    if (!list)
    {
      return css::keywords::Auto {};
    }

    css::computed::TouchActionValueEnumSet result;
    for (const auto &item : *list)
    {
      switch (item.ValueId())
      {
        case css::ValueId::PanX:      result.Value.Add(css::computed::TouchActionValue::PanX); break;
        case css::ValueId::PanY:      result.Value.Add(css::computed::TouchActionValue::PanY); break;
        case css::ValueId::PinchZoom: result.Value.Add(css::computed::TouchActionValue::PinchZoom); break;
        default:                      state.SetCurrentPropertyInvalidAtComputedValueTime(); return css::keywords::Auto {};
      }
    }
    return result;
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

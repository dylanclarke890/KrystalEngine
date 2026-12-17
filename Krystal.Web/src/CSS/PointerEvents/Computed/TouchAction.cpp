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

#include "Krystal.Web/CSS/PointerEvents/Computed/TouchAction.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/PointerEvents/Specified/TouchAction.hpp"

namespace krys::web::css
{
  EnumSet<web::TouchAction>
    ToPlatform<computed::TouchAction>::operator()(const computed::TouchAction &value) noexcept
  {
    return krys::SwitchOn(
      value, [](const keywords::Auto &) -> EnumSet<web::TouchAction> { return web::TouchAction::Auto; },
      [](const keywords::None &) -> EnumSet<web::TouchAction> { return web::TouchAction::None; },
      [](const keywords::Manipulation &) -> EnumSet<web::TouchAction>
      { return web::TouchAction::Manipulation; },
      [](const computed::TouchActionValueEnumSet &set) -> EnumSet<web::TouchAction>
      {
        EnumSet<web::TouchAction> result;
        for (auto action : set)
        {
          switch (action)
          {
            case computed::TouchActionValue::PanX:      result.Add(web::TouchAction::PanX); break;
            case computed::TouchActionValue::PanY:      result.Add(web::TouchAction::PanY); break;
            case computed::TouchActionValue::PinchZoom: result.Add(web::TouchAction::PinchZoom); break;
          }
        }
        return result;
      });
  }
}

namespace krys::web::css::traits
{
  computed::TouchAction
    ToComputed<computed::TouchAction>::operator()(const specified::TouchAction &value) noexcept
  {
    using computed::TouchActionValue;
    return krys::SwitchOn(
      value,
      [](const specified::TouchActionKeywords &combination) -> computed::TouchAction
      {
        computed::TouchActionValueEnumSet result;
        if (combination.Get<keywords::PanX>())
        {
          result->Add(TouchActionValue::PanX);
        }
        if (combination.Get<keywords::PanY>())
        {
          result->Add(TouchActionValue::PanY);
        }
        if (combination.Get<keywords::PinchZoom>())
        {
          result->Add(TouchActionValue::PinchZoom);
        }
        return krys::move(result);
      },
      [](auto keyword) -> computed::TouchAction { return keyword; });
  }
}

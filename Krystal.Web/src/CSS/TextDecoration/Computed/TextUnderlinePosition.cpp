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

#include "Krystal.Web/CSS/TextDecoration/Computed/TextUnderlinePosition.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/TextDecoration/Specified/TextUnderlinePosition.hpp"

namespace krys::web::css::traits
{
  computed::TextUnderlinePosition ToComputed<computed::TextUnderlinePosition>::operator()(
    const specified::TextUnderlinePosition &value) noexcept
  {
    using computed::TextUnderlinePositionValue;
    return krys::SwitchOn(
      value, [](keywords::Auto) -> computed::TextUnderlinePosition { return keywords::Auto {}; },
      [](const specified::TextUnderlinePositionKeywords &combination) -> computed::TextUnderlinePosition
      {
        computed::TextUnderlinePosition::Set result;
        if (combination.Get<specified::TextUnderlinePositionVertical>())
        {
          result->Add(krys::SwitchOn(
            *combination.Get<specified::TextUnderlinePositionVertical>(),
            [](keywords::Under) { return TextUnderlinePositionValue::Under; },
            [](keywords::FromFont) { return TextUnderlinePositionValue::FromFont; }));
        }
        if (combination.Get<specified::TextUnderlinePositionSide>())
        {
          result->Add(krys::SwitchOn(
            *combination.Get<specified::TextUnderlinePositionSide>(),
            [](keywords::Left) { return TextUnderlinePositionValue::Left; },
            [](keywords::Right) { return TextUnderlinePositionValue::Right; }));
        }
        return result;
      });
  }
}

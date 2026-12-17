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

#include "Krystal.Web/CSS/Speech/Computed/SpeakAs.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Speech/Specified/SpeakAs.hpp"

namespace krys::web::css::traits
{
  computed::SpeakAs ToComputed<computed::SpeakAs>::operator()(const specified::SpeakAs &value) noexcept
  {
    using computed::SpeakAsValue;
    return krys::SwitchOn(
      value, [](keywords::Normal) -> computed::SpeakAs { return keywords::Normal {}; },
      [](const specified::SpeakAsKeywords &combination) -> computed::SpeakAs
      {
        computed::SpeakAs::Set result;
        if (combination.Get<keywords::SpellOut>())
        {
          result->Add(SpeakAsValue::SpellOut);
        }
        if (combination.Get<keywords::Digits>())
        {
          result->Add(SpeakAsValue::Digits);
        }
        if (combination.Get<specified::SpeakAsPunctuation>())
        {
          result->Add(krys::SwitchOn(
            *combination.Get<specified::SpeakAsPunctuation>(),
            [](keywords::LiteralPunctuation) { return SpeakAsValue::LiteralPunctuation; },
            [](keywords::NoPunctuation) { return SpeakAsValue::NoPunctuation; }));
        }
        return result;
      });
  }
}

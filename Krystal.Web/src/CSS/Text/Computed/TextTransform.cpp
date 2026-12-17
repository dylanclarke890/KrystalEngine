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

#include "Krystal.Web/CSS/Text/Computed/TextTransform.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Text/Specified/TextTransform.hpp"

namespace krys::web::css::traits
{
  computed::TextTransform
    ToComputed<computed::TextTransform>::operator()(const specified::TextTransform &value) noexcept
  {
    using computed::TextTransformValue;
    return krys::SwitchOn(
      value, [](keywords::None) -> computed::TextTransform { return keywords::None {}; },
      [](keywords::MathAuto) -> computed::TextTransform { return {TextTransformValue::MathAuto}; },
      [](const specified::TextTransformKeywords &combination) -> computed::TextTransform
      {
        computed::TextTransform::Set result;
        if (combination.Get<specified::TextTransformCase>())
        {
          result->Add(krys::SwitchOn(
            *combination.Get<specified::TextTransformCase>(),
            [](keywords::Capitalize) { return TextTransformValue::Capitalize; },
            [](keywords::Uppercase) { return TextTransformValue::Uppercase; },
            [](keywords::Lowercase) { return TextTransformValue::Lowercase; }));
        }
        if (combination.Get<keywords::FullWidth>())
        {
          result->Add(TextTransformValue::FullWidth);
        }
        if (combination.Get<keywords::FullSizeKana>())
        {
          result->Add(TextTransformValue::FullSizeKana);
        }
        return result;
      });
  }
}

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

#include "Krystal.Web/CSS/Masking/Computed/MaskBorderRepeat.hpp"

#include "Krystal.Web/CSS/Borders/Computed/BorderImageRepeat.hpp"
#include "Krystal.Web/CSS/Borders/Specified/BorderImageRepeat.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"

namespace krys::web::css::traits
{
  computed::MaskBorderRepeat
    ToComputed<computed::MaskBorderRepeat>::operator()(const specified::BorderImageRepeat &repeat) noexcept
  {
    auto convert = [](const specified::BorderImageRepeatRule &rule)
    {
      return krys::SwitchOn(
        rule, [](const keywords::Stretch &) { return css::computed::NinePieceImageRule::Stretch; },
        [](const keywords::Repeat &) { return css::computed::NinePieceImageRule::Repeat; },
        [](const keywords::Round &) { return css::computed::NinePieceImageRule::Round; },
        [](const keywords::Space &) { return css::computed::NinePieceImageRule::Space; });
    };
    return computed::MaskBorderRepeat {convert(repeat.Values->Width()), convert(repeat.Values->Height())};
  }
}

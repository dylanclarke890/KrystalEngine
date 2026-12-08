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

#include "Krystal.Web/Css/Animations/Computed/SingleAnimationTimeline.hpp"

#include "Krystal.Web/Css/Animations/Specified/SingleAnimationTimeline.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueIdMappings.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueOrKeywordConversion.hpp"

namespace krys::web::css
{
  computed::SingleAnimationTimeline
    ToComputed<computed::SingleAnimationTimeline>::operator()(const specified::SingleAnimationTimeline &value,
                                                              const style::BuilderState &state) noexcept
  {
    using Computed = computed::SingleAnimationTimeline;
    return krys::SwitchOn(
      value.Value, [](keywords::Auto keyword) -> Computed { return keyword; },
      [](keywords::None keyword) -> Computed { return keyword; }, [](const CustomIdentifier &name) -> Computed
      { return CustomIdentifier {name}; }, [](const specified::ScrollFunction &scroll) -> Computed
      { return style::ToComputedScrollFunction(scroll); },
      [&](const specified::ViewFunction &view) -> Computed
      { return style::ToComputedViewFunction(view, state); });
  }
}

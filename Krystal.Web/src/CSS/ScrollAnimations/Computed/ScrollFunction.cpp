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

#include "Krystal.Web/CSS/ScrollAnimations/Computed/ScrollFunction.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"

namespace krys::web::css
{
  computed::ScrollFunction ToComputedScrollFunction(const specified::ScrollFunction &value) noexcept
  {
    const auto &parameters = value.Parameters;
    auto scroller = parameters ? parameters->Get<specified::Scroller>() : null;
    auto axis = parameters ? parameters->Get<specified::ScrollTimelineAxis>() : null;
    return computed::ScrollFunction {computed::ScrollFunctionParameters {
      scroller ? ToComputed<css::computed::Scroller>(*scroller) : css::computed::Scroller::Nearest,
      axis ? ToComputed<ScrollAxis>(*axis) : ScrollAxis::Block}};
  }
}

namespace krys::web::css::traits
{
  void Serialise<computed::ScrollFunctionParameters>::operator()(
    StringBuilder &builder, const computed::ScrollFunctionParameters &value) noexcept
  {
    auto hasScroller = value.Scroller != css::computed::Scroller::Nearest;
    auto hasAxis = value.Axis != ScrollAxis::Block;

    bool needsSpace = false;
    if (hasScroller)
    {
      css::Serialise(builder, value.Scroller);
      needsSpace = true;
    }

    if (hasAxis)
    {
      if (needsSpace)
      {
        builder.Append(u8' ');
      }
      css::Serialise(builder, value.Axis);
    }
  }
}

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

#include "Krystal.Web/Css/Motion/Computed/OffsetPosition.hpp"

#include "Krystal.Web/Css/Motion/Specified/OffsetPosition.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthWrapperBlending.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesBlending.hpp"

namespace krys::web::style
{
  bool Blending<css::computed::OffsetPosition>::CanBlend(const css::computed::OffsetPosition &a,
                                                         const css::computed::OffsetPosition &b) noexcept
  {
    return a.IsPosition() && b.IsPosition();
  }

  bool Blending<css::computed::OffsetPosition>::RequiresInterpolationForAccumulativeIteration(
    const css::computed::OffsetPosition &a, const css::computed::OffsetPosition &b) noexcept
  {
    krys_debug_assert(CanBlend(a, b));
    return style::RequiresInterpolationForAccumulativeIteration(*a.TryPosition(), *b.TryPosition());
  }

  css::computed::OffsetPosition
    Blending<css::computed::OffsetPosition>::Blend(const css::computed::OffsetPosition &a,
                                                   const css::computed::OffsetPosition &b,
                                                   const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1.0);
      return context.Progress ? b : a;
    }

    krys_debug_assert(CanBlend(a, b));
    return css::computed::OffsetPosition {style::Blend(*a.TryPosition(), *b.TryPosition(), context)};
  }
}

namespace krys::web::css
{
  computed::OffsetPosition
    ToComputed<computed::OffsetPosition>::operator()(const specified::OffsetPosition &value,
                                                     const style::BuilderState &state) noexcept
  {
    return krys::SwitchOn(
      value.Value, [&](const specified::Position &position) -> computed::OffsetPosition
      { return computed::OffsetPosition {ConvertToComputed<computed::Position>(position, state)}; },
      [](const auto &keyword) -> computed::OffsetPosition { return computed::OffsetPosition {keyword}; });
  }
}

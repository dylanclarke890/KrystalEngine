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

#include "Krystal.Web/CSS/Inline/Computed/BaselineShift.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Inline/Specified/BaselineShift.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css::traits
{
  computed::BaselineShift
    ToComputed<computed::BaselineShift>::operator()(const specified::BaselineShift &value,
                                                    const ComputationContext &context) noexcept
  {
    return krys::SwitchOn(value,
                          [&](const auto &value) -> computed::BaselineShift
                          {
                            if constexpr (specified::PrimitiveKeyword<remove_cvref_t<decltype(value)>>)
                            {
                              return value;
                            }
                            else
                            {
                              return computed::BaselineShiftLength {
                                css::ToComputed(specified::LengthPercentage<> {value}, context)};
                            }
                          });
  }

  bool Blend<computed::BaselineShift>::CanBlend(const computed::BaselineShift &a,
                                                const computed::BaselineShift &b) noexcept
  {
    return a._value.index() == b._value.index();
  }

  bool Blend<computed::BaselineShift>::RequiresInterpolationForAccumulativeIteration(
    const computed::BaselineShift &a, const computed::BaselineShift &b) noexcept
  {
    if (a._value.index() != b._value.index())
    {
      return true;
    }
    if (!a.IsLength())
    {
      return false;
    }
    return css::RequiresInterpolationForAccumulativeIteration(*a.TryLength(), *b.TryLength());
  }

  computed::BaselineShift Blend<computed::BaselineShift>::operator()(const computed::BaselineShift &a,
                                                                     const computed::BaselineShift &b,
                                                                     const BlendingContext &context) noexcept
  {
    if (!a.IsLength() || !b.IsLength())
    {
      return context.Progress < 0.5 ? a : b;
    }

    krys_debug_assert(CanBlend(a, b));
    return css::Blend(*a.TryLength(), *b.TryLength(), context);
  }
}

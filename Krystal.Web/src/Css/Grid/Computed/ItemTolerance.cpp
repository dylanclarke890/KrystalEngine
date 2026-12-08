/*
 * Copyright (C) 2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Grid/Computed/ItemTolerance.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/NumericTypesConversions.hpp"

namespace krys::web::css
{
  bool Blending<computed::ItemTolerance>::CanBlend(const computed::ItemTolerance &a,
                                                   const computed::ItemTolerance &b) noexcept
  {
    // Can only blend if both are length-percentage values
    return !a.IsNormal() && !a.IsInfinite() && !b.IsNormal() && !b.IsInfinite();
  }

  computed::ItemTolerance Blending<computed::ItemTolerance>::Blend(const computed::ItemTolerance &a,
                                                                   const computed::ItemTolerance &b,
                                                                   const BlendingContext &context) noexcept
  {
    if (context.IsDiscrete)
    {
      krys_debug_assert(!context.Progress || context.Progress == 1);
      return context.Progress ? b : a;
    }

    krys_debug_assert(!a.IsNormal());
    krys_debug_assert(!a.IsInfinite());
    krys_debug_assert(!b.IsNormal());
    krys_debug_assert(!b.IsInfinite());

    // Both must be length-percentage values
    return a.SwitchOn(
      [&](const computed::LengthPercentage<NonNegativeUnzoomed> &aValue)
      {
        return b.SwitchOn(
          [&](const computed::LengthPercentage<NonNegativeUnzoomed> &bValue) -> computed::ItemTolerance
          { return css::Blend(aValue, bValue, context); },
          [&](const auto &) -> computed::ItemTolerance
          {
            krys_debug_assert_msg(false, "Unreachable");
            return a;
          });
      },
      [&](const auto &) -> computed::ItemTolerance
      {
        krys_debug_assert_msg(false, "Unreachable");
        return a;
      });
  }
}

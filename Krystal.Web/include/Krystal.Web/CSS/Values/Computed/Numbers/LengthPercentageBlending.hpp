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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentage.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::css
{
  /// @brief Blends as `LengthPercentage` does, or discretely if either is a keyword.
  template <computed::LengthPercentageOrKeywordDerived T>
  KRYS_NODISCARD T BlendLengthPercentageOrKeyword(const T &a, const T &b,
                                                  const BlendingContext &context) noexcept
  {
    if (!a.IsSpecified() || !b.IsSpecified())
    {
      return context.Progress < 0.5 ? a : b;
    }

    // The ends of a margin's animation keep their quirk.
    if (a.HasSameType(b) && !a.IsCalculated() && context.IsReplace())
    {
      if (!context.Progress)
      {
        return a;
      }

      if (context.Progress == 1)
      {
        return b;
      }
    }

    return T {Blend(*a.TryLengthPercentage(), *b.TryLengthPercentage(), context)};
  }
}

namespace krys::web::css::traits
{
  template <computed::LengthPercentageOrKeywordDerived T>
  struct Blend<T>
  {
    KRYS_NODISCARD bool CanBlend(const T &a, const T &b) noexcept
    {
      return a.HasSameType(b) || (a.IsSpecified() && b.IsSpecified());
    }

    KRYS_NODISCARD bool RequiresInterpolationForAccumulativeIteration(const T &a, const T &b) noexcept
    {
      return !a.HasSameType(b) || a.IsCalculated() || b.IsCalculated();
    }

    KRYS_NODISCARD T operator()(const T &a, const T &b, const BlendingContext &context) noexcept
    {
      return BlendLengthPercentageOrKeyword(a, b, context);
    }
  };
}

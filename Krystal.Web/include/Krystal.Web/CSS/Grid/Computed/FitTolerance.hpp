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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Grid/Specified/FitTolerance.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentage.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-grid-3/#propdef-fit-tolerance
  struct FitTolerance : computed::LengthPercentageOrKeyword<NonNegative, keywords::Normal, keywords::Infinite>
  {
    using Base::Base;

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsNormal() const noexcept
    {
      return HoldsAlternative<keywords::Normal>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsInfinite() const noexcept
    {
      return HoldsAlternative<keywords::Infinite>();
    }
  };

  KRYS_NODISCARD inline FitTolerance InitialFitTolerance() noexcept
  {
    return keywords::Normal {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Blend<computed::FitTolerance>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::FitTolerance &,
                                        const computed::FitTolerance &) noexcept;

    KRYS_NODISCARD computed::FitTolerance operator()(const computed::FitTolerance &,
                                                     const computed::FitTolerance &,
                                                     const BlendingContext &) noexcept;
  };

  template <>
  struct Shape<computed::FitTolerance> : VariantShape
  {
  };
}

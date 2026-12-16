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
#include "Krystal.Web/CSS/Sizing/Specified/PreferredSize.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentage.hpp"
#include "Krystal.Web/CSS/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web::css
{
  struct FlexBasis;
}

namespace krys::web::css::computed
{
  struct MinimumSize;

  // FIXME: Support fit-content(<length-percentage [0,∞]>), <calc-size()> and contain.
  /// @see https://drafts.csswg.org/css-sizing-3/#preferred-size-properties
  /// @see https://drafts.csswg.org/css-sizing-4/#sizing-values
  struct PreferredSize
      : computed::LengthPercentageOrKeyword<NonNegative, keywords::Auto, keywords::MinContent,
                                            keywords::MaxContent, keywords::FitContent, keywords::Stretch>
  {
    using Base::Base;

    // `PreferredSize` is a structural twin to `MinimumSize` and therefore can be losslessly converted.
    KRYS_NODISCARD MinimumSize AsMinimumSize() const noexcept;

    // `PreferredSize` is a structural subset of `FlexBasis` and therefore can be losslessly converted.
    KRYS_NODISCARD computed::FlexBasis AsFlexBasis() const noexcept;

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsAuto() const noexcept
    {
      return HoldsAlternative<keywords::Auto>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsMinContent() const noexcept
    {
      return HoldsAlternative<keywords::MinContent>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsMaxContent() const noexcept
    {
      return HoldsAlternative<keywords::MaxContent>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsFitContent() const noexcept
    {
      return HoldsAlternative<keywords::FitContent>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsFillAvailable() const noexcept
    {
      return HoldsAlternative<keywords::Stretch>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsIntrinsic() const noexcept
    {
      return HoldsAlternative<keywords::MinContent>() || HoldsAlternative<keywords::MaxContent>()
             || HoldsAlternative<keywords::Stretch>() || HoldsAlternative<keywords::FitContent>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsIntrinsicOrAuto() const noexcept
    {
      return HoldsAlternative<keywords::MinContent>() || HoldsAlternative<keywords::MaxContent>()
             || HoldsAlternative<keywords::Stretch>() || HoldsAlternative<keywords::FitContent>()
             || HoldsAlternative<keywords::Auto>();
    }

  private:
    friend struct computed::FlexBasis;
    friend struct MinimumSize;
  };

  using PreferredSizePair = SpaceSeparated<WidthAndHeight<PreferredSize>>;

  KRYS_NODISCARD inline PreferredSize InitialWidth() noexcept
  {
    return keywords::Auto {};
  }

  KRYS_NODISCARD inline PreferredSize InitialHeight() noexcept
  {
    return keywords::Auto {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<computed::PreferredSize> : VariantShape
  {
  };
}

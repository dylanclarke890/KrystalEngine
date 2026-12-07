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

#include "Krystal.Web/Css/Modules/Flexbox/Specified/FlexBasis.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapper.hpp"

namespace krys::web::css::computed
{
  struct PreferredSize;
}

namespace krys::web::css::computed
{
  // <'flex-basis'> = content | <‘width’>
  // https://drafts.csswg.org/css-flexbox/#propdef-flex-basis
  struct FlexBasis
      : css::computed::LengthWrapperBase<css::computed::LengthPercentage<css::NonNegativeUnzoomed>,
                                         css::keywords::Content, css::keywords::Auto,
                                         css::keywords::MinContent, css::keywords::MaxContent,
                                         css::keywords::FitContent, css::keywords::Stretch>
  {
    using Base::Base;

    // `FlexBasis` is a superset of `PreferredSize` and therefore this conversion can fail when type is
    // `content`.
    KRYS_NODISCARD Maybe<css::computed::PreferredSize> TryPreferredSize() const noexcept;

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsContent() const noexcept
    {
      return HoldsAlternative<css::keywords::Content>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsAuto() const noexcept
    {
      return HoldsAlternative<css::keywords::Auto>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsMinContent() const noexcept
    {
      return HoldsAlternative<css::keywords::MinContent>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsMaxContent() const noexcept
    {
      return HoldsAlternative<css::keywords::MaxContent>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsFitContent() const noexcept
    {
      return HoldsAlternative<css::keywords::FitContent>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsFillAvailable() const noexcept
    {
      return HoldsAlternative<css::keywords::Stretch>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsIntrinsic() const noexcept
    {
      return HoldsAlternative<css::keywords::MinContent>() || HoldsAlternative<css::keywords::MaxContent>()
             || HoldsAlternative<css::keywords::Stretch>() || HoldsAlternative<css::keywords::FitContent>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsIntrinsicOrAuto() const noexcept
    {
      return HoldsAlternative<css::keywords::MinContent>() || HoldsAlternative<css::keywords::MaxContent>()
             || HoldsAlternative<css::keywords::Stretch>() || HoldsAlternative<css::keywords::FitContent>()
             || HoldsAlternative<css::keywords::Auto>();
    }
  };

  template <>
  constexpr bool LengthWrapperParsesTyped<FlexBasis> = true;
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::FlexBasis)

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
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-text-decor-4/#propdef-text-underline-offset
  struct TextUnderlineOffset : computed::LengthPercentageOrKeyword<All, keywords::Auto>
  {
    using Base::Base;

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsAuto() const noexcept
    {
      return HoldsAlternative<keywords::Auto>();
    }

    KRYS_NODISCARD float Resolve(const ComputedStyle &, float autoValue = 0.0f) const noexcept;
  };

  KRYS_NODISCARD inline TextUnderlineOffset InitialTextUnderlineOffset() noexcept
  {
    return keywords::Auto {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Blend<computed::TextUnderlineOffset>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::TextUnderlineOffset &,
                                        const computed::TextUnderlineOffset &,
                                        const lerp::Context &) noexcept;

    KRYS_NODISCARD computed::TextUnderlineOffset operator()(const computed::TextUnderlineOffset &,
                                                            const computed::TextUnderlineOffset &,
                                                            const lerp::Context &) noexcept;
  };

  template <>
  struct Shape<computed::TextUnderlineOffset> : VariantShape
  {
  };
}

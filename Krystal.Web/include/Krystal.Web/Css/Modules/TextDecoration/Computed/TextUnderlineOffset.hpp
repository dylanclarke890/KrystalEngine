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

#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapper.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLengthPercentage.hpp"

namespace krys::web::css::computed
{
  // <'text-underline-offset'> = auto | <length-percentage>
  // https://drafts.csswg.org/css-text-decor-4/#propdef-text-underline-offset
  struct TextUnderlineOffset
      : css::computed::LengthWrapperBase<css::computed::LengthPercentage<css::AllUnzoomed>,
                                         css::keywords::Auto>
  {
    using Base::Base;

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsAuto() const noexcept
    {
      return HoldsAlternative<css::keywords::Auto>();
    }

    KRYS_NODISCARD float Resolve(const RenderStyle &, float autoValue = 0.0f) const noexcept;
  };

  template <>
  constexpr bool LengthWrapperParsesTyped<TextUnderlineOffset> = true;
}

namespace krys::web::style
{
  // MARK: - Blending

  template <>
  struct Blending<css::computed::TextUnderlineOffset>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::TextUnderlineOffset &,
                                        const css::computed::TextUnderlineOffset &, const RenderStyle &,
                                        const RenderStyle &) noexcept;

    KRYS_NODISCARD static css::computed::TextUnderlineOffset Blend(const css::computed::TextUnderlineOffset &,
                                                                   const css::computed::TextUnderlineOffset &,
                                                                   const RenderStyle &, const RenderStyle &,
                                                                   const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::TextUnderlineOffset)

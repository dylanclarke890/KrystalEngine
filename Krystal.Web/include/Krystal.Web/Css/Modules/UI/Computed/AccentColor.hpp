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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Web/Css/Modules/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/ColorOrAuto.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::css::computed
{
  // <'accent-color'> = auto | <color>
  // https://drafts.csswg.org/css-ui-4/#propdef-accent-color
  struct AccentColor : css::ValueOrKeyword<css::computed::Color, css::keywords::Auto>
  {
    using Base::Base;

    /// @brief The typed specified value it converts from.
    using Specified = css::specified::ColorOrAuto;

    KRYS_NODISCARD bool IsAuto() const noexcept
    {
      return IsKeyword();
    }

    KRYS_NODISCARD bool IsColor() const noexcept
    {
      return IsValue();
    }

    KRYS_NODISCARD Maybe<css::computed::Color> TryColor() const noexcept
    {
      return TryValue();
    }

    // Returns the color or a `currentColor` singleton if `auto`.
    const css::computed::Color &ColorOrCurrentColor() const;
  };
}

namespace krys::web::style
{
  // MARK: - Blending

  template <>
  struct Blending<css::computed::AccentColor>
  {
    KRYS_NODISCARD static bool Equals(const css::computed::AccentColor &, const css::computed::AccentColor &,
                                      const RenderStyle &, const RenderStyle &) noexcept;

    KRYS_NODISCARD static bool CanBlend(const css::computed::AccentColor &,
                                        const css::computed::AccentColor &) noexcept;

    KRYS_NODISCARD static constexpr bool
      RequiresInterpolationForAccumulativeIteration(const css::computed::AccentColor &,
                                                    const css::computed::AccentColor &) noexcept
    {
      return true;
    }

    KRYS_NODISCARD css::computed::AccentColor Blend(const css::computed::AccentColor &,
                                                    const css::computed::AccentColor &, const RenderStyle &,
                                                    const RenderStyle &, const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::AccentColor);

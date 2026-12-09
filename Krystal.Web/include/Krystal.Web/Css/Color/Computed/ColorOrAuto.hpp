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

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/Color/Specified/ColorOrAuto.hpp"
#include "Krystal.Web/Css/Values/Generic/ValueOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::lerp
{
  struct Context;
}

namespace krys::web::css::computed
{
  /// @brief `accent-color`'s and `caret-color`'s value.
  // auto | <color>
  // https://drafts.csswg.org/css-ui-4/#propdef-accent-color
  // https://drafts.csswg.org/css-ui-4/#propdef-caret-color
  struct ColorOrAuto : css::ValueOrKeyword<css::computed::Color, css::keywords::Auto>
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

    /// @brief The colour, or `currentcolor` for `auto`.
    KRYS_NODISCARD const css::computed::Color &ColorOrCurrentColor() const noexcept;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Blend<computed::ColorOrAuto>
  {
    KRYS_NODISCARD static bool Equals(const computed::ColorOrAuto &, const computed::ColorOrAuto &,
                                      const css::lerp::Context &) noexcept;

    KRYS_NODISCARD static bool CanBlend(const computed::ColorOrAuto &,
                                        const computed::ColorOrAuto &) noexcept;

    KRYS_NODISCARD static constexpr bool
      RequiresInterpolationForAccumulativeIteration(const computed::ColorOrAuto &,
                                                    const computed::ColorOrAuto &) noexcept
    {
      return true;
    }

    KRYS_NODISCARD computed::ColorOrAuto operator()(const computed::ColorOrAuto &,
                                                    const computed::ColorOrAuto &,
                                                    const css::lerp::Context &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::ColorOrAuto);

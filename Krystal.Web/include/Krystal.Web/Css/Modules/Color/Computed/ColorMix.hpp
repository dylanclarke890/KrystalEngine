/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Colour/ColourInterpolationMethod.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/ColorMix.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypes.hpp"

namespace krys::web::style
{
  struct ColorResolutionState;
}

namespace krys::web::css::computed
{
  /// @brief A `color-mix()` that couldn't be resolved during style building because a component depends on
  /// `currentcolor`.
  struct ColorMix
  {
    struct Component
    {
      using PercentageType = css::computed::Percentage<css::Range {0, 100}>;

      css::computed::Color Color;
      Maybe<PercentageType> Percentage;

      KRYS_NODISCARD bool operator==(const Component &) const noexcept = default;
    };

    krys::ColourInterpolationMethod ColourInterpolationMethod;
    Component MixComponents1;
    Component MixComponents2;

    KRYS_NODISCARD bool operator==(const ColorMix &) const noexcept = default;
  };

  KRYS_NODISCARD Colour ResolveColor(const ColorMix &colorMix, const Colour &currentColor) noexcept;

  KRYS_NODISCARD bool ContainsCurrentColor(const ColorMix &colorMix) noexcept;

  void SerialisationForCSSTokenization(StringBuilder &builder, const css::SerialisationContext &context,
                                       const ColorMix &colorMix) noexcept;

  KRYS_NODISCARD CSSOMString SerialisationForCSSTokenization(const css::SerialisationContext &context,
                                                             const ColorMix &colorMix) noexcept;
}

namespace krys::web::style
{
  KRYS_NODISCARD css::computed::Color ToStyleColor(const css::specified::ColorMix &unresolved,
                                                   ColorResolutionState &state) noexcept;
}

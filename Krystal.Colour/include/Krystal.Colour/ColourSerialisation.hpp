/*
 * Copyright (C) 2020-2021 Apple Inc. All rights reserved.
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

#include "Krystal.Colour/ColourSpace.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/String.hpp"

namespace krys
{
  class Colour;
  struct ColourInterpolationMethod;
  class StringBuilder;

  enum class ColourInterpolationColourSpace : uint8;

  enum class HueInterpolationMethod : uint8;

  /// @brief Returns the colour serialised according to CSS.
  /// @see https://drafts.csswg.org/css-color-4/#serializing-color-values
  KRYS_NODISCARD utf8_string SerialisationForCss(const Colour &colour) noexcept;

  /// @brief Returns the colour serialised according to HTML5.
  /// @see https://html.spec.whatwg.org/multipage/canvas.html#fill-and-stroke-styles (10 September 2015).
  KRYS_NODISCARD utf8_string SerialisationForHtml(const Colour &colour) noexcept;

  /// @brief Returns the colour serialised for DumpRenderTree: #RRGGBB, #RRGGBBAA or the CSS serialisation.
  KRYS_NODISCARD utf8_string SerialisationForRenderTreeAsText(const Colour &colour) noexcept;

  /// @brief Returns the CSS name of the colour space, as used by `color()`.
  KRYS_NODISCARD utf8_stringview CssName(ColourSpace colourSpace) noexcept;

  /// @brief Returns the CSS name of the interpolation colour space, as used by `in <space>`.
  KRYS_NODISCARD utf8_stringview CssName(ColourInterpolationColourSpace colourSpace) noexcept;

  /// @brief Appends the hue interpolation method as CSS writes it after its space: nothing for the default
  /// (shorter), otherwise a space and `<method> hue`.
  void SerialisationForCss(StringBuilder &builder, HueInterpolationMethod method) noexcept;

  /// @brief Appends the interpolation method as CSS writes it after `in`: its space, then its hue method.
  void SerialisationForCss(StringBuilder &builder, const ColourInterpolationMethod &method) noexcept;

  /// @brief Returns the interpolation method as CSS writes it after `in`.
  KRYS_NODISCARD utf8_string SerialisationForCss(const ColourInterpolationMethod &method) noexcept;
}

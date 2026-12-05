/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/ContrastColor.hpp"

namespace krys::web::style
{
  struct ColorResolutionState;
}

namespace krys::web::css::computed
{
  /// @brief A `contrast-color()` that couldn't be resolved during style building because its colour depends
  /// on `currentcolor`.
  struct ContrastColor
  {
    css::computed::Color Color;

    KRYS_NODISCARD bool operator==(const ContrastColor &) const noexcept = default;
  };

  KRYS_NODISCARD Colour ResolveColor(const ContrastColor &contrastColor, const Colour &currentColor) noexcept;

  KRYS_NODISCARD bool ContainsCurrentColor(const ContrastColor &contrastColor) noexcept;

  void SerialisationForCSSTokenization(StringBuilder &builder, const css::SerialisationContext &context,
                                       const ContrastColor &contrastColor) noexcept;

  KRYS_NODISCARD CSSOMString SerialisationForCSSTokenization(const css::SerialisationContext &context,
                                                             const ContrastColor &contrastColor) noexcept;
}

namespace krys::web::style
{
  KRYS_NODISCARD css::computed::Color ToStyleColor(const css::specified::ContrastColor &unresolved,
                                                   ColorResolutionState &state) noexcept;
}

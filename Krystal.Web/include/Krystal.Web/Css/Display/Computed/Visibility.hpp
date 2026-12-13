/*
 * Copyright (C) 2016-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css::computed
{
  /// @brief Whether a box is drawn: `collapse` also removes table rows, columns and their groups from layout.
  // <'visibility'> = visible | hidden | collapse
  // https://drafts.csswg.org/css-display-4/#propdef-visibility
  enum class Visibility : uint8
  {
    Visible,
    Hidden,
    Collapse,
  };

  consteval Visibility MaxEnumValue(Visibility) noexcept
  {
    return Visibility::Collapse;
  }

  consteval auto EnumKeywords(Visibility) noexcept
  {
    return KeywordTable<Visibility>({
      {Visibility::Visible, KeywordId::Visible},
      {Visibility::Hidden, KeywordId::Hidden},
      {Visibility::Collapse, KeywordId::Collapse},
    });
  }
}

namespace krys::web::css::traits
{
  /// @brief Visible everywhere between the ends if either is `visible`, and discrete otherwise.
  // https://drafts.csswg.org/web-animations-1/#animating-visibility
  template <>
  struct Blend<computed::Visibility>
  {
    KRYS_NODISCARD static bool CanBlend(computed::Visibility from, computed::Visibility to) noexcept;

    KRYS_NODISCARD computed::Visibility operator()(computed::Visibility from, computed::Visibility to,
                                                   const BlendingContext &context) noexcept;
  };
}

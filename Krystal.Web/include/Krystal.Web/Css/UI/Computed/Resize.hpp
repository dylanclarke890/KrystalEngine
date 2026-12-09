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

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/UI/Specified/Resize.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"

namespace krys::web::css
{
  class StyleBuilderState;
}

namespace krys::web::css::computed
{
  /// @brief Which of a scroll container's dimensions the user can resize.
  // <'resize'> = none | both | horizontal | vertical | block | inline
  // https://drafts.csswg.org/css-ui-4/#propdef-resize
  enum class Resize : uint8
  {
    None,
    Both,
    Horizontal,
    Vertical,
    Block,
    Inline,
  };

  consteval Resize MaxEnumValue(Resize) noexcept
  {
    return Resize::Inline;
  }

  consteval auto EnumKeywords(Resize) noexcept
  {
    return KeywordTable<Resize>({
      {Resize::None, ValueId::None},
      {Resize::Both, ValueId::Both},
      {Resize::Horizontal, ValueId::Horizontal},
      {Resize::Vertical, ValueId::Vertical},
      {Resize::Block, ValueId::Block},
      {Resize::Inline, ValueId::Inline},
    });
  }
}

namespace krys::web::css::traits
{
  // NOTE: Custom conversion is required to resolve `-internal-textarea-auto`.
  template <>
  struct ToComputed<computed::Resize>
  {
    KRYS_NODISCARD computed::Resize operator()(const specified::Resize &,
                                               const css::StyleBuilderState &) noexcept;
  };
}

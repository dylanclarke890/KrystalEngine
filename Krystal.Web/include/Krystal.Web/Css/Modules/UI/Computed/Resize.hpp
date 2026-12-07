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

#include "Krystal.Web/Css/Modules/Values/Internals/KeywordMappings.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::css::specified
{
  struct ResizeKeyword;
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
}

namespace krys::web::style
{
  // MARK: - Conversion

  // NOTE: Custom conversion is required to resolve `-internal-textarea-auto`.
  template <>
  struct SpecifiedConversion<css::computed::Resize>
  {
    KRYS_NODISCARD css::computed::Resize operator()(BuilderState &,
                                                    const css::specified::ResizeKeyword &) noexcept;
  };
}

namespace krys::web
{
#define KRYS_MAPPING_TYPE css::computed::Resize
#define KRYS_MAPPING_FOR_EACH(CASE)                                                                          \
  CASE(Both)                                                                                                 \
  CASE(Horizontal) CASE(Vertical) CASE(Block) CASE(Inline) CASE(None)
  KRYS_DEFINE_TO_FROM_VALUE_ID_FUNCTIONS
#undef KRYS_MAPPING_TYPE
#undef KRYS_MAPPING_FOR_EACH
}

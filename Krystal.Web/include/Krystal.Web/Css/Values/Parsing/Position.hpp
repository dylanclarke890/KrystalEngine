/*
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

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"

namespace krys::web::css
{
  struct PropertyParserState;
  class TokenRange;

  namespace parse_property
  {
    // https://drafts.csswg.org/css-values/#position

    KRYS_NODISCARD Maybe<css::specified::Position> ConsumePosition(TokenRange &tokens,
                                                                   PropertyParserState &state) noexcept;

    /// @brief A `<bg-position>`, which can also have three components, such as `left 10px top`.
    KRYS_NODISCARD Maybe<css::specified::Position>
      ConsumeBackgroundPosition(TokenRange &tokens, PropertyParserState &state) noexcept;

    /// @brief A `<position>` of at most two components, as in `transform-origin`, which has a length after
    /// it.
    KRYS_NODISCARD Maybe<css::specified::Position>
      ConsumeOneOrTwoComponentPosition(TokenRange &tokens, PropertyParserState &state) noexcept;

    KRYS_NODISCARD Maybe<css::specified::PositionX> ConsumePositionX(TokenRange &tokens,
                                                                     PropertyParserState &state) noexcept;

    KRYS_NODISCARD Maybe<css::specified::PositionY> ConsumePositionY(TokenRange &tokens,
                                                                     PropertyParserState &state) noexcept;

    /// @brief A position of `shape()`'s `<horizontal-line-command>`.
    KRYS_NODISCARD Maybe<css::specified::TwoComponentPositionHorizontal>
      ConsumeTwoComponentPositionHorizontal(TokenRange &tokens, PropertyParserState &state) noexcept;

    /// @brief A position of `shape()`'s `<vertical-line-command>`.
    KRYS_NODISCARD Maybe<css::specified::TwoComponentPositionVertical>
      ConsumeTwoComponentPositionVertical(TokenRange &tokens, PropertyParserState &state) noexcept;
  }
}

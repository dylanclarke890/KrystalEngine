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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"

namespace krys::web::css::specified
{
  struct ScrollbarGutter;
}

namespace krys::web::css
{
  struct PropertyParserResult;
  struct PropertyParserState;
  class PropertyShorthand;
  class TokenRange;

  namespace parse_property
  {
    /// @brief Parses the `overflow` shorthand into `overflow-x` and `overflow-y`.
    // <'overflow'> = <'overflow-block'>{1,2}
    // https://drafts.csswg.org/css-overflow-3/#propdef-overflow
    KRYS_NODISCARD bool ConsumeOverflowShorthand(TokenRange &tokens, PropertyParserState &state,
                                                 const PropertyShorthand &shorthand,
                                                 PropertyParserResult &result) noexcept;

    /// @brief Parses the `line-clamp` shorthand into `max-lines`, `block-ellipsis` and `continue`.
    // <'line-clamp'> = none | [ <integer [1,inf]> || <'block-ellipsis'> ]
    // https://drafts.csswg.org/css-overflow-4/#propdef-line-clamp
    KRYS_NODISCARD bool ConsumeLineClampShorthand(TokenRange &tokens, PropertyParserState &state,
                                                  const PropertyShorthand &shorthand,
                                                  PropertyParserResult &result) noexcept;

    // <'scrollbar-gutter'> = auto | stable && both-edges?
    // https://drafts.csswg.org/css-overflow-3/#propdef-scrollbar-gutter
    KRYS_NODISCARD Maybe<css::specified::ScrollbarGutter>
      ConsumeScrollbarGutter(TokenRange &tokens, PropertyParserState &state) noexcept;
  }
}

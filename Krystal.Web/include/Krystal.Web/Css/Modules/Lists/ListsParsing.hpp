/*
 * Copyright (C) 2016-2022 Apple Inc. All rights reserved.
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

namespace krys::web::css::specified
{
  struct CounterDirectives;
  struct ListStyleType;
}

namespace krys::web::css
{
  struct PropertyParserResult;
  struct PropertyParserState;
  class PropertyShorthand;
  class TokenRange;
  class Value;

  namespace parse_property
  {
    KRYS_NODISCARD Maybe<css::specified::CounterDirectives>
      ConsumeCounterReset(TokenRange &tokens, PropertyParserState &state) noexcept;

    KRYS_NODISCARD Maybe<css::specified::CounterDirectives>
      ConsumeCounterIncrement(TokenRange &tokens, PropertyParserState &state) noexcept;

    KRYS_NODISCARD Maybe<css::specified::CounterDirectives>
      ConsumeCounterSet(TokenRange &tokens, PropertyParserState &state) noexcept;

    /// @brief Parses the `list-style` shorthand into its longhands.
    // https://drafts.csswg.org/css-lists-3/#propdef-list-style
    KRYS_NODISCARD bool ConsumeListStyleShorthand(TokenRange &tokens, PropertyParserState &state,
                                                  const PropertyShorthand &shorthand,
                                                  PropertyParserResult &result) noexcept;

    // <'list-style-type'> = <counter-style> | <string> | none
    // https://drafts.csswg.org/css-lists-3/#propdef-list-style-type
    KRYS_NODISCARD Maybe<css::specified::ListStyleType>
      ConsumeListStyleType(TokenRange &tokens, PropertyParserState &state) noexcept;
  }
}

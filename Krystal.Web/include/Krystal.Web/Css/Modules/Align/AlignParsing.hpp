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

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"

namespace krys::web::css::specified
{
  struct AlignContent;
  struct AlignItems;
  struct AlignSelf;
  struct JustifyContent;
  struct JustifyItems;
  struct JustifySelf;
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
    /// @grammar <'align-content'>
    /// @see https://drafts.csswg.org/css-align/#propdef-align-content
    KRYS_NODISCARD Maybe<css::specified::AlignContent>
      ConsumeAlignContent(TokenRange &tokens, PropertyParserState &state) noexcept;

    /// @grammar <'justify-content'>
    /// @see https://drafts.csswg.org/css-align/#propdef-justify-content
    KRYS_NODISCARD Maybe<css::specified::JustifyContent>
      ConsumeJustifyContent(TokenRange &tokens, PropertyParserState &state) noexcept;

    /// @grammar <'align-self'>
    /// @see https://drafts.csswg.org/css-align/#propdef-align-self
    KRYS_NODISCARD Maybe<css::specified::AlignSelf> ConsumeAlignSelf(TokenRange &tokens,
                                                                     PropertyParserState &state) noexcept;

    /// @grammar <'justify-self'>
    /// @see https://drafts.csswg.org/css-align/#propdef-justify-self
    KRYS_NODISCARD Maybe<css::specified::JustifySelf> ConsumeJustifySelf(TokenRange &tokens,
                                                                         PropertyParserState &state) noexcept;

    /// @grammar <'align-items'>
    /// @see https://drafts.csswg.org/css-align/#propdef-align-items
    KRYS_NODISCARD Maybe<css::specified::AlignItems> ConsumeAlignItems(TokenRange &tokens,
                                                                       PropertyParserState &state) noexcept;

    /// @grammar <'justify-items'>
    /// @see https://drafts.csswg.org/css-align/#propdef-justify-items
    KRYS_NODISCARD Maybe<css::specified::JustifyItems>
      ConsumeJustifyItems(TokenRange &tokens, PropertyParserState &state) noexcept;

    /// @brief Parses `place-content`, `place-items`, `place-self` or `gap` into its two longhands: the second
    /// repeats the first when it's omitted.
    KRYS_NODISCARD bool ConsumeAlignShorthand(TokenRange &tokens, PropertyParserState &state,
                                              const PropertyShorthand &shorthand,
                                              PropertyParserResult &result) noexcept;
  }
}

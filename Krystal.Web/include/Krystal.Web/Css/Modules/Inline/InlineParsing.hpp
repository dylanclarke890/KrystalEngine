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
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Modules/Inline/Specified/VerticalAlign.hpp"

namespace krys::web::css::specified
{
  struct InitialLetter;
  struct LineBoxContain;
  struct LineFitEdge;
  struct TextBoxEdge;
}

namespace krys::web::css
{
  class PropertyShorthand;
  struct PropertyParserResult;
  struct PropertyParserState;
  class TokenRange;

  namespace parse_property
  {
    // MARK: <'line-fit-edge'> consuming
    // https://drafts.csswg.org/css-inline-3/#propdef-line-fit-edge
    KRYS_NODISCARD Maybe<css::specified::LineFitEdge> ConsumeLineFitEdge(TokenRange &tokens,
                                                                         PropertyParserState &state) noexcept;

    // MARK: <'text-box-edge'> consuming
    // https://drafts.csswg.org/css-inline-3/#propdef-text-box-edge
    KRYS_NODISCARD Maybe<css::specified::TextBoxEdge> ConsumeTextBoxEdge(TokenRange &tokens,
                                                                         PropertyParserState &state) noexcept;

    /// @brief Parses the `text-box` shorthand into its longhands.
    // https://drafts.csswg.org/css-inline-3/#propdef-text-box
    KRYS_NODISCARD bool ConsumeTextBoxShorthand(TokenRange &tokens, PropertyParserState &state,
                                                const PropertyShorthand &shorthand,
                                                PropertyParserResult &result) noexcept;

    // <'initial-letter'> = normal | <number [0,∞]>{1,2}
    // https://drafts.csswg.org/css-inline-3/#propdef-initial-letter
    KRYS_NODISCARD Maybe<css::specified::InitialLetter>
      ConsumeInitialLetter(TokenRange &tokens, PropertyParserState &state) noexcept;
  }
}

namespace krys::web::css::parse_property
{
  // <'vertical-align'>
  // https://drafts.csswg.org/css2/#propdef-vertical-align
  KRYS_NODISCARD Maybe<css::specified::VerticalAlign>
    ConsumeVerticalAlign(TokenRange &tokens, PropertyParserState &state) noexcept;
}

namespace krys::web::css::parse_property
{
  // <'-internal-line-box-contain'> = none | [ block || inline || font || glyphs || replaced || inline-box ||
  //                                   initial-letter ]
  KRYS_NODISCARD Maybe<css::specified::LineBoxContain>
    ConsumeLineBoxContain(TokenRange &tokens, PropertyParserState &state) noexcept;
}

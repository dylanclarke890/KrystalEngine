/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Syntax/ParserMode.hpp"

namespace krys::web::css
{
  class AllowedSymbols;

  /// @brief What's allowed where a number or a `calc()` is parsed.
  struct NumberParsingOptions
  {
    bool AllowAnchor {false};

    bool AllowAnchorSize {false};

    /// @brief Whether 0 is an <angle>. That's only so in a few legacy cases.
    /// @see https://drafts.csswg.org/css-values-4/#angles
    bool AllowUnitlessZeroAngle {false};

    /// @brief Whether 0 is a <length>. It isn't where that would be ambiguous with a <number>.
    /// @see https://drafts.csswg.org/css-values-4/#lengths
    bool AllowUnitlessZeroLength {true};

    Maybe<ParserMode> OverrideParserMode {null};

    /// @brief The keywords that stand for numbers, such as the channels of a relative colour, if there are
    /// any.
    const AllowedSymbols *Symbols {nullptr};
  };
}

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
#include "Krystal.Web/Css/CounterStyles/Specified/AdditiveSymbols.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleFallback.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleNegative.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStylePad.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleRangeDescriptor.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSpeakAs.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSymbol.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSymbols.hpp"
#include "Krystal.Web/Css/CounterStyles/Specified/CounterStyleSystemDescriptor.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Syntax/ParserMode.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"

namespace krys::web::css::specified
{
  struct AdditiveSymbols;
  struct CounterStyleNegative;
  struct CounterStylePad;
  struct CounterStyleRangeDescriptor;
  struct CounterStyleSystemDescriptor;
}

namespace krys::web::css
{
  struct PropertyParserState;
  class TokenRange;

  namespace parse_property
  {
    // https://drafts.csswg.org/css-counter-styles-3/

    // MARK: <counter-style> consumer
    KRYS_NODISCARD Maybe<CustomIdentifier> ConsumeCounterStyle(TokenRange &tokens) noexcept;

    // MARK: @counter-style consumer
    KRYS_NODISCARD CSSOMStringAtom ConsumeCounterStyleNameInPrelude(
      TokenRange &prelude, ParserMode mode = ParserMode::HTMLStandard) noexcept;

    // MARK: @counter-style descriptor consumers
    KRYS_NODISCARD Maybe<css::specified::CounterStyleSymbol>
      ConsumeCounterStyleSymbol(TokenRange &tokens, PropertyParserState &state) noexcept;

    KRYS_NODISCARD Maybe<css::specified::CounterStyleSymbols>
      ConsumeCounterStyleSymbols(TokenRange &tokens, PropertyParserState &state) noexcept;

    KRYS_NODISCARD Maybe<css::specified::CounterStyleNegative>
      ConsumeCounterStyleNegative(TokenRange &tokens, PropertyParserState &state) noexcept;

    KRYS_NODISCARD Maybe<css::specified::CounterStylePad>
      ConsumeCounterStylePad(TokenRange &tokens, PropertyParserState &state) noexcept;

    KRYS_NODISCARD Maybe<css::specified::CounterStyleFallback>
      ConsumeCounterStyleFallback(TokenRange &tokens, PropertyParserState &state) noexcept;

    KRYS_NODISCARD Maybe<css::specified::CounterStyleSpeakAs>
      ConsumeCounterStyleSpeakAs(TokenRange &tokens, PropertyParserState &state) noexcept;

    KRYS_NODISCARD Maybe<css::specified::CounterStyleSystemDescriptor>
      ConsumeCounterStyleSystem(TokenRange &tokens, PropertyParserState &state) noexcept;

    KRYS_NODISCARD Maybe<css::specified::CounterStyleRangeDescriptor>
      ConsumeCounterStyleRange(TokenRange &tokens, PropertyParserState &state) noexcept;

    KRYS_NODISCARD Maybe<css::specified::AdditiveSymbols>
      ConsumeCounterStyleAdditiveSymbols(TokenRange &tokens, PropertyParserState &state) noexcept;
  }
}

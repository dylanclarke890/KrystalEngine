/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"

namespace krys::web::css::specified
{
  struct ColorScheme;
}

namespace krys::web::css
{
  class TokenRange;
  class Value;

  struct ParserContext;
  struct PropertyParserState;

  namespace parse_property
  {
    // <'color-scheme'> = normal | [ light | dark | <custom-ident> ]+ && only?
    // https://drafts.csswg.org/css-color-adjust/#propdef-color-scheme

    // MARK: <'color-scheme'> consuming (unresolved)
    KRYS_NODISCARD Maybe<specified::ColorScheme>
      ConsumeUnresolvedColorScheme(TokenRange &tokens, PropertyParserState &state) noexcept;

    // MARK: <'color-scheme'> parsing (unresolved)
    KRYS_NODISCARD Maybe<specified::ColorScheme>
      ParseUnresolvedColorScheme(CSSOMStringView string, const ParserContext &context) noexcept;

    // MARK: <'color-scheme'> consuming (Value)
    KRYS_NODISCARD Maybe<css::specified::ColorScheme> ConsumeColorScheme(TokenRange &tokens,
                                                                         PropertyParserState &state) noexcept;
  }
}

/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Values/Identifiers/String.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/CSSOM/Markup.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"

namespace krys::web::css::traits
{
  namespace
  {
    template <typename T>
    KRYS_NODISCARD Maybe<T> ParseStringAs(TokenRange &tokens) noexcept
    {
      if (tokens.Peek().Type() != TokenType::String)
      {
        return null;
      }
      return T {tokens.ConsumeIncludingWhitespace().IdentCodePoints()};
    }
  }

  Maybe<CSSOMString> Parse<CSSOMString>::operator()(TokenRange &tokens, PropertyParserState &,
                                                    const NumberParsingOptions &) noexcept
  {
    return ParseStringAs<CSSOMString>(tokens);
  }

  Maybe<CSSOMStringAtom> Parse<CSSOMStringAtom>::operator()(TokenRange &tokens, PropertyParserState &,
                                                            const NumberParsingOptions &) noexcept
  {
    return ParseStringAs<CSSOMStringAtom>(tokens);
  }

  void Serialise<CSSOMString>::operator()(StringBuilder &builder, const CSSOMString &value) noexcept
  {
    SerialiseString(value, builder);
  }

  void Serialise<CSSOMStringAtom>::operator()(StringBuilder &builder, const CSSOMStringAtom &value) noexcept
  {
    SerialiseString(value.ToString(), builder);
  }
}

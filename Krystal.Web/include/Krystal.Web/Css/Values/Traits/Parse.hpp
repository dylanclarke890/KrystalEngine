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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsingOptions.hpp"

namespace krys::web::css
{
  struct PropertyParserState;
  class TokenRange;

  namespace traits
  {
    /// @brief Parses a @p T. It gives null, and leaves the tokens as they were, if they don't start with one:
    ///
    /// template <>
    /// struct traits::Parse<T>
    /// {
    ///   Maybe<T> operator()(TokenRange &, PropertyParserState &, const NumberParsingOptions &) noexcept;
    /// };
    ///
    /// The numbers' is in NumberParsing.hpp.
    template <typename T>
    struct Parse;
  }

  /// @brief The @p T that @p tokens start with, or null if they don't.
  /// @param options What's allowed in its numbers.
  template <typename T>
  KRYS_NODISCARD Maybe<T> Parse(TokenRange &tokens, PropertyParserState &state,
                                const NumberParsingOptions &options = {}) noexcept
  {
    return traits::Parse<T> {}(tokens, state, options);
  }

  /// @brief One of several types, tried in order.
  template <typename T, typename U, typename... Ts>
  KRYS_NODISCARD Maybe<Variant<T, U, Ts...>> Parse(TokenRange &tokens, PropertyParserState &state,
                                                   const NumberParsingOptions &options = {}) noexcept
  {
    return traits::Parse<Variant<T, U, Ts...>> {}(tokens, state, options);
  }
}

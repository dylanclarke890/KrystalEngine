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

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Syntax/Token.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Generic/Range.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserOptions.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/AllowedSymbols.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web::css
{
  template <typename>
  struct ConsumerDefinition;

  /// @brief Used to check that a specialization of ConsumerDefinition exists.
  struct HasConsumerDefinition
  {
  private:
    template <typename T, typename U = decltype(ConsumerDefinition<T> {})>
    KRYS_NODISCARD constexpr static bool Exists(int) noexcept
    {
      return true;
    }

    template <typename T>
    KRYS_NODISCARD constexpr static bool Exists(char) noexcept
    {
      return false;
    }

  public:
    template <typename T>
    KRYS_NODISCARD constexpr static bool Check() noexcept
    {
      return Exists<T>(0);
    }
  };

  template <typename T>
  struct KeywordConsumer
  {
    constexpr static TokenType TokenType = TokenType::Ident;

    KRYS_NODISCARD static Maybe<T> Consume(TokenRange &tokens, PropertyParserState &, const AllowedSymbols &,
                                           PropertyParserOptions) noexcept
    {
      krys_debug_assert(tokens.Peek().Type() == TokenType::Ident);

      if (tokens.Peek().ValueId() == T::Value)
      {
        tokens.Discard();
        tokens.DiscardWhitespace();

        return T {};
      }

      return null;
    }
  };
}

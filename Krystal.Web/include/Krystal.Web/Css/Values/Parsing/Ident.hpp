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

#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/CSSOM/ParserIdioms.hpp"
#include "Krystal.Web/Css/Syntax/Token.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include <ranges>

namespace krys::web::css::parse_property
{
#pragma region <ident>

  KRYS_NODISCARD inline Maybe<ValueId> ConsumeIdent(TokenRange &tokens) noexcept
  {
    if (tokens.Peek().Type() != TokenType::Ident)
    {
      return null;
    }

    const auto &token = tokens.ConsumeIncludingWhitespace();

    return token.ValueId();
  }

  inline void DiscardIdent(TokenRange &tokens) noexcept
  {
    if (tokens.Peek().Type() == TokenType::Ident)
    {
      tokens.DiscardIncludingWhitespace();
    }
  }

  template <ValueId... Names>
  KRYS_NODISCARD constexpr bool IdentMatches(ValueId valueId) noexcept
  {
    return ((valueId == Names) || ...);
  }

  template <ValueId... Names>
  KRYS_NODISCARD Maybe<ValueId> ConsumeIdent(TokenRange &tokens) noexcept
  {
    if (tokens.Peek().Type() != TokenType::Ident || !IdentMatches<Names...>(tokens.Peek().ValueId()))
    {
      return null;
    }

    const auto &token = tokens.ConsumeIncludingWhitespace();

    return token.ValueId();
  }

  template <typename Predicate, typename... Args>
  KRYS_NODISCARD Maybe<ValueId> ConsumeIdent(TokenRange &tokens, Predicate predicate, Args &&...args) noexcept
  {
    if (auto keyword = tokens.Peek().ValueId(); predicate(keyword, std::forward<Args>(args)...))
    {
      tokens.DiscardIncludingWhitespace();

      return keyword;
    }

    return null;
  }

  /// @brief Maps the next token's identifier with `mapping`, without consuming it.
  /// @param mapping Takes a `ValueId` and returns a `Maybe` of the mapped value (`null` if unmapped).
  template <Callable<ValueId> TMapping>
  KRYS_NODISCARD auto PeekIdentUsingMapping(TokenRange &tokens, TMapping mapping) noexcept
  {
    return mapping(tokens.Peek().ValueId());
  }

  /// @brief Consumes the next token if `mapping` maps its identifier to a value.
  /// @param mapping Takes a `ValueId` and returns a `Maybe` of the mapped value (`null` if unmapped).
  template <Callable<ValueId> TMapping>
  KRYS_NODISCARD auto ConsumeIdentUsingMapping(TokenRange &tokens, TMapping mapping) noexcept
  {
    auto value = mapping(tokens.Peek().ValueId());
    if (value)
    {
      tokens.DiscardIncludingWhitespace();
    }
    return value;
  }

#pragma endregion

#pragma region <custom-ident> - https://drafts.csswg.org/css-values/#custom-idents

  KRYS_NODISCARD inline Maybe<CSSOMString> ConsumeCustomIdent(TokenRange &tokens) noexcept
  {
    if (tokens.Peek().Type() != TokenType::Ident || !IsValidCustomIdentifier(tokens.Peek().ValueId()))
    {
      return null;
    }

    auto &token = tokens.ConsumeIncludingWhitespace();

    return CSSOMString(token.IdentCodePoints());
  }

#pragma endregion

#pragma region <dashed-ident> - https://drafts.csswg.org/css-values/#dashed-idents

  KRYS_NODISCARD inline Maybe<CSSOMString> ConsumeDashedIdent(TokenRange &tokens) noexcept
  {
    auto tokensCopy = tokens;

    auto identifier = ConsumeCustomIdent(tokens);
    if (!identifier || !identifier->starts_with(u8"--"))
    {
      tokens = tokensCopy;
      return null;
    }

    return identifier;
  }

#pragma endregion
}

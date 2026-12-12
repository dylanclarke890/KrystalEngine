/*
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
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsingOptions.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/SymbolTable.hpp"

namespace krys::web::css
{
  class TokenRange;

  struct ParserContext;
  struct PropertyParserState;

  enum class NumericKind : uint8;
}

namespace krys::web::css::specified::calc
{
  struct SimplificationOptions;
  struct Tree;

  struct ParserOptions
  {
    /// @brief The context in which the parse is taking place.
    NumericKind Kind;

    /// @brief The allowed numeric range for the calculated result.
    NumericRange Range;

    /// @brief Contains additional symbols that can be used in the calculation. These will need to be resolved
    /// before the calculation can be resolved.
    css::AllowedSymbols AllowedSymbols;

    /// @brief Contains options about the specific property the calc() is intended to be used with.
    NumberParsingOptions NumberOptions;
  };

  /// @brief Parses and simplifies the provided TokenRange into a Tree. Returns `null` on failure.
  KRYS_NODISCARD Maybe<Tree> ParseAndSimplify(TokenRange &range, PropertyParserState &state,
                                              const ParserOptions &options,
                                              const SimplificationOptions &simplificationOptions) noexcept;

  /// @brief Returns whether the provided KeywordId is one of the functions that should be parsed as a calc().
  KRYS_NODISCARD constexpr bool IsCalcFunction(KeywordId functionId) noexcept
  {
    switch (functionId)
    {
      case KeywordId::Calc:
      case KeywordId::Min:
      case KeywordId::Max:
      case KeywordId::Clamp:
      case KeywordId::Pow:
      case KeywordId::Sqrt:
      case KeywordId::Hypot:
      case KeywordId::Sin:
      case KeywordId::Cos:
      case KeywordId::Tan:
      case KeywordId::Exp:
      case KeywordId::Log:
      case KeywordId::Asin:
      case KeywordId::Acos:
      case KeywordId::Atan:
      case KeywordId::Atan2:
      case KeywordId::Abs:
      case KeywordId::Sign:
      case KeywordId::Round:
      case KeywordId::Mod:
      case KeywordId::Rem:
      case KeywordId::Progress:
      case KeywordId::Random:
      case KeywordId::SiblingCount:
      case KeywordId::SiblingIndex:
      case KeywordId::Anchor:
      case KeywordId::AnchorSize:
      {
        return true;
      }
      default:
      {
        return false;
      }
    }
  }
}

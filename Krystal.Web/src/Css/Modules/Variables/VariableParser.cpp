// Copyright 2015 The Chromium Authors. All rights reserved.
// Copyright (C) 2016-2021 Apple Inc. All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//    * Redistributions of source code must retain the above copyright
// notice, this list of conditions and the following disclaimer.
//    * Redistributions in binary form must reproduce the above
// copyright notice, this list of conditions and the following disclaimer
// in the documentation and/or other materials provided with the
// distribution.
//    * Neither the name of Google Inc. nor the names of its
// contributors may be used to endorse or promote products derived from
// this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#include "Krystal.Web/Css/Modules/Variables/VariableParser.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Web/Css/Internals/KeywordLookup.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/ParserIdioms.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Values/GlobalKeyword.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Variables/Computed/CustomProperty.hpp"
#include "Krystal.Web/Css/Modules/Variables/Specified/CustomProperty.hpp"
#include "Krystal.Web/Css/Modules/Variables/VariableData.hpp"
#include "Krystal.Web/Css/Modules/Variables/VariableReference.hpp"

namespace krys::web::css
{
  bool VariableParser::IsValidVariableName(const Token &token) noexcept
  {
    if (token.Type() != TokenType::Ident)
    {
      return false;
    }

    return IsCustomPropertyName(token.IdentCodePoints());
  }

  namespace
  {
    KRYS_NODISCARD bool IsValidConstantName(const Token &token) noexcept
    {
      return token.Type() == TokenType::Ident;
    }

    KRYS_NODISCARD bool IsValidVariableReference(TokenRange range,
                                                 const ParserContext &parserContext) noexcept;

    KRYS_NODISCARD bool IsValidConstantReference(TokenRange range,
                                                 const ParserContext &parserContext) noexcept;

    KRYS_NODISCARD bool IsValidDashedFunction(TokenRange range, const ParserContext &parserContext) noexcept;

    struct ClassifyBlockResult
    {
      bool HasReferences {false};
      bool HasTopLevelBraceBlockMixedWithOtherValues {false};
      bool HasEmptyTopLevelBraceBlock {false};
    };

    KRYS_NODISCARD Maybe<ClassifyBlockResult> ClassifyBlock(TokenRange range,
                                                            const ParserContext &parserContext) noexcept
    {
      struct ClassifyBlockState
      {
        TokenRange Range;
        bool IsTopLevelBlock = true;
        bool HasOtherValues = false;
        uint32 TopLevelBraceBlocks = 0u;
        bool DoneWithThisRange = false;
      };

      List<ClassifyBlockState> stack;
      stack.push_back(ClassifyBlockState {.Range = range});

      auto result = ClassifyBlockResult {};

      while (!stack.empty())
      {
        auto &current = stack.back();
        if (current.DoneWithThisRange)
        {
          // If there is a top level brace block, the value should contains only that.
          if (current.TopLevelBraceBlocks > 1u
              || (current.TopLevelBraceBlocks == 1u && current.HasOtherValues))
          {
            result.HasTopLevelBraceBlockMixedWithOtherValues = true;
          }
          stack.pop_back();
          continue;
        }

        if (current.Range.IsAtEnd())
        {
          current.DoneWithThisRange = true;
          continue;
        }

        if (current.IsTopLevelBlock)
        {
          auto tokenType = current.Range.Peek().Type();
          if (tokenType != TokenType::Whitespace)
          {
            if (tokenType == TokenType::OpenCurly)
            {
              current.TopLevelBraceBlocks++;
            }
            else
            {
              current.HasOtherValues = true;
            }
          }
        }

        if (current.Range.Peek().IsBlockStart())
        {
          const Token &token = current.Range.Peek();
          TokenRange block = current.Range.ConsumeBlock();
          block.DiscardWhitespace();

          if (token.Type() == TokenType::OpenCurly && current.IsTopLevelBlock && block.IsAtEnd())
          {
            result.HasEmptyTopLevelBraceBlock = true;
          }

          if (token.FunctionId() == ValueId::Var)
          {
            if (!IsValidVariableReference(block, parserContext))
            {
              return {};
            }
            result.HasReferences = true;
            continue;
          }
          if (token.FunctionId() == ValueId::Env)
          {
            if (!IsValidConstantReference(block, parserContext))
            {
              return {};
            }
            result.HasReferences = true;
            continue;
          }
          if (token.Type() == TokenType::Function && IsCustomPropertyName(token.IdentCodePoints()))
          {
            // https://drafts.csswg.org/css-mixins/#typedef-dashed-function
            if (!IsValidDashedFunction(block, parserContext))
            {
              return {};
            }
            result.HasReferences = true;
            continue;
          }
          // Nested block, not top-level. This invalidates `current`.
          stack.push_back(ClassifyBlockState {.Range = block, .IsTopLevelBlock = false});
          continue;
        }

        krys_debug_assert(!current.Range.Peek().IsBlockEnd());

        const Token &token = current.Range.Consume();
        switch (token.Type())
        {
          case TokenType::AtKeyword: break;
          case TokenType::Delim:
          {
            if (token.Delimiter() == U'!' && current.IsTopLevelBlock)
            {
              return {};
            }
            break;
          }
          case TokenType::CloseParen:
          case TokenType::CloseCurly:
          case TokenType::CloseSquare:
          case TokenType::BadString:
          case TokenType::BadUrl:      return {};
          case TokenType::Semicolon:
          {
            if (current.IsTopLevelBlock)
            {
              return {};
            }
            break;
          }
          default: break;
        }
      }

      return result;
    }

    bool IsValidVariableReference(TokenRange range, const ParserContext &parserContext) noexcept
    {
      range.DiscardWhitespace();
      if (!VariableParser::IsValidVariableName(range.ConsumeIncludingWhitespace()))
      {
        return false;
      }
      if (range.IsAtEnd())
      {
        return true;
      }

      if (!parse_property::ConsumeComma(range))
      {
        return false;
      }
      if (range.IsAtEnd())
      {
        return true;
      }

      return ClassifyBlock(range, parserContext).has_value();
    }

    bool IsValidConstantReference(TokenRange range, const ParserContext &parserContext) noexcept
    {
      range.DiscardWhitespace();
      if (!IsValidConstantName(range.ConsumeIncludingWhitespace()))
      {
        return false;
      }
      if (range.IsAtEnd())
      {
        return true;
      }

      if (!parse_property::ConsumeComma(range))
      {
        return false;
      }
      if (range.IsAtEnd())
      {
        return true;
      }

      return ClassifyBlock(range, parserContext).has_value();
    }

    bool IsValidDashedFunction(TokenRange range, const ParserContext &parserContext) noexcept
    {
      // <dashed-function> --*( <declaration-value>#? )
      range.DiscardWhitespace();

      auto validateArgument = [&](TokenRange argumentRange)
      {
        if (argumentRange.IsAtEnd())
        {
          return false;
        }

        // https://drafts.csswg.org/css-values-5/#component-function-commas
        // Empty brace blocks are just empty values.
        auto result = ClassifyBlock(argumentRange, parserContext);
        return result && !result->HasTopLevelBraceBlockMixedWithOtherValues
               && !result->HasEmptyTopLevelBraceBlock;
      };

      size_t index = 0uz;
      while (auto argumentRange = parse_property::ConsumeArgument(range, index))
      {
        if (!validateArgument(*argumentRange))
        {
          return false;
        }
        ++index;
      }
      return true;
    }

    struct VariableType
    {
      Maybe<GlobalKeyword> Keyword;
      css::ClassifyBlockResult ClassifyBlockResult {};
    };

    KRYS_NODISCARD Maybe<VariableType> ClassifyVariableRange(TokenRange range,
                                                             const ParserContext &parserContext) noexcept
    {
      range.DiscardWhitespace();

      if (range.Peek().Type() == TokenType::Ident)
      {
        auto rangeCopy = range;
        auto id = range.ConsumeIncludingWhitespace().ValueId();
        if (auto keyword = ParseGlobalKeyword(id); range.IsAtEnd() && keyword)
        {
          return VariableType {.Keyword = *keyword};
        }
        // No fast path, restart with the complete range.
        range = rangeCopy;
      }

      auto classifyBlockResult = ClassifyBlock(range, parserContext);
      if (!classifyBlockResult)
      {
        return {};
      }

      return VariableType {.ClassifyBlockResult = *classifyBlockResult};
    }
  }

  bool VariableParser::ContainsValidVariableReferences(TokenRange range,
                                                       const ParserContext &parserContext) noexcept
  {
    auto type = ClassifyVariableRange(range, parserContext);
    if (!type)
    {
      return false;
    }

    return type->ClassifyBlockResult.HasReferences
           && !type->ClassifyBlockResult.HasTopLevelBraceBlockMixedWithOtherValues;
  }

  Maybe<specified::CustomProperty>
    VariableParser::ParseDeclarationValue(const CSSOMStringAtom &variableName, TokenRange range,
                                          const ParserContext &parserContext) noexcept
  {
    auto type = ClassifyVariableRange(range, parserContext);
    if (!type)
    {
      return null;
    }

    if (type->Keyword)
    {
      return specified::CustomProperty {.Name = variableName, .Value = *type->Keyword};
    }

    if (type->ClassifyBlockResult.HasReferences)
    {
      return specified::CustomProperty {.Name = variableName,
                                        .Value = VariableReference::Create(range, parserContext)};
    }

    return specified::CustomProperty {.Name = variableName,
                                      .Value = VariableData::Create(range, parserContext)};
  }

  RefPtr<const style::CustomProperty>
    VariableParser::ParseInitialValueForUniversalSyntax(const CSSOMStringAtom &variableName,
                                                        TokenRange range) noexcept
  {
    auto type = ClassifyVariableRange(range, StrictParserContext());

    if (!type || type->Keyword || type->ClassifyBlockResult.HasReferences)
    {
      return nullptr;
    }

    return style::CustomProperty::CreateForVariableData(variableName, VariableData::Create(range));
  }
}

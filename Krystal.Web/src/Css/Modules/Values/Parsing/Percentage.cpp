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

#include "Krystal.Web/Css/Modules/Values/Parsing/Percentage.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"

namespace krys::web::css::parse_property
{
  RefPtr<PrimitiveValue> ConsumePercentageDividedBy100OrNumber(TokenRange &tokens,
                                                               PropertyParserState &state) noexcept
  {
    using NumberConsumer = ConsumerDefinition<css::specified::Number<>>;
    using PercentageConsumer = ConsumerDefinition<css::specified::Percentage<>>;

    auto &token = tokens.Peek();

    switch (token.Type())
    {
      case TokenType::Function:
      {
        if (auto value = NumberConsumer::FunctionToken::Consume(tokens, state, {}, {}))
        {
          return PrimitiveValueResolver<css::specified::Number<>>::Resolve(*value);
        }

        if (auto value = PercentageConsumer::FunctionToken::Consume(tokens, state, {}, {}))
        {
          return PrimitiveValueResolver<css::specified::Percentage<>>::Resolve(*value);
        }

        break;
      }
      case TokenType::Number:
      {
        if (auto value = NumberConsumer::NumberToken::Consume(tokens, state, {}, {}))
        {
          return PrimitiveValueResolver<css::specified::Number<>>::Resolve(*value);
        }

        break;
      }
      case TokenType::Percentage:
      {
        if (auto value = PercentageConsumer::PercentageToken::Consume(tokens, state, {}, {}))
        {
          return PrimitiveValue::Create(value->Value / 100.0);
        }

        break;
      }
      default:
      {
        break;
      }
    }

    return nullptr;
  }
}

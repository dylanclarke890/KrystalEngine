/*
 * Copyright (C) 2008-2021 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/ColorAdjust/Specified/ColorScheme.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::ColorScheme>
    Parse<specified::ColorScheme>::operator()(TokenRange &tokens, PropertyParserState &,
                                              const NumberParsingOptions &) noexcept
  {
    if (tokens.Peek().KeywordId() == KeywordId::Normal)
    {
      tokens.DiscardIncludingWhitespace();

      // NOTE: `normal` is represented in ColorScheme as an empty list of schemes.
      return specified::ColorScheme {.Schemes = {}, .Only = {}};
    }

    auto copy = tokens;
    Maybe<specified::ColorScheme> result = specified::ColorScheme {.Schemes = {}, .Only = {}};

    if (copy.Peek().KeywordId() == KeywordId::Only)
    {
      copy.DiscardIncludingWhitespace();

      result->Only = keywords::Only {};
    }

    while (!copy.IsAtEnd())
    {
      if (copy.Peek().Type() != TokenType::Ident)
      {
        return null;
      }

      auto id = copy.Peek().KeywordId();
      switch (id)
      {
        case KeywordId::Normal:
        {
          // `normal` is only allowed as a single value, and was handled earlier.
          // Don't allow it in the list.
          return null;
        }
        case KeywordId::Only:
        {
          // `only` can either appear first, handled before the loop, or last,
          // handled here.
          if (result->Only)
          {
            return null;
          }

          copy.DiscardIncludingWhitespace();
          result->Only = keywords::Only {};

          if (!copy.IsAtEnd())
          {
            return null;
          }

          break;
        }
        default:
        {
          if (!IsValidCustomIdentifier(id))
          {
            return null;
          }

          auto value = CSSOMStringAtom {copy.Consume().IdentCodePoints()};
          copy.DiscardWhitespace();

          result->Schemes->push_back(CustomIdentifier {krys::move(value)});
          break;
        }
      }
    }

    if (result->Schemes.empty())
    {
      return null;
    }

    tokens = copy;
    return result;
  }

  void Serialise<specified::ColorScheme>::operator()(StringBuilder &builder,
                                                     const specified::ColorScheme &value) noexcept
  {
    if (value.IsNormal())
    {
      css::Serialise(builder, keywords::Normal {});
      return;
    }

    css::Serialise(builder, value.Schemes);
    if (value.Only)
    {
      builder.Append(u8' ');
      css::Serialise(builder, *value.Only);
    }
  }
}

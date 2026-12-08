/*
 * Copyright (C) 2016-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/WillChange/WillChangeParsing.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Internals/KeywordLookup.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/WillChange/Specified/WillChange.hpp"

namespace krys::web::css::parse_property
{
  KRYS_NODISCARD Maybe<css::specified::WillChange> ConsumeWillChange(TokenRange &tokens,
                                                                     PropertyParserState &state) noexcept
  {
    // <'will-change'> = auto | <animateable-feature>#
    // https://drafts.csswg.org/css-will-change/#propdef-will-change
    using css::specified::WillChange;
    if (ConsumeIdent<ValueId::Auto>(tokens))
    {
      return WillChange {keywords::Auto {}};
    }

    // Every comma-separated list of identifiers is a valid will-change value, unless the list includes an
    // explicitly disallowed identifier.
    CommaSeparated<SmallList<css::specified::AnimateableFeature, 0>> features;
    while (!tokens.IsAtEnd())
    {
      switch (tokens.Peek().ValueId())
      {
        case ValueId::Contents:
        {
          tokens.DiscardIncludingWhitespace();
          features->push_back(keywords::Contents {});
          break;
        }
        case ValueId::ScrollPosition:
        {
          tokens.DiscardIncludingWhitespace();
          features->push_back(keywords::ScrollPosition {});
          break;
        }
        case ValueId::None:
        case ValueId::All:
        case ValueId::Auto:
        {
          return null;
        }
        default:
        {
          if (tokens.Peek().Type() != TokenType::Ident)
          {
            return null;
          }

          PropertyId propertyId = PropertyIdFromName(tokens.Peek().IdentCodePoints());
          if (propertyId == PropertyId::WillChange)
          {
            return null;
          }

          if (propertyId != PropertyId::Invalid && IsExposed(propertyId, &state.Context.PropertySettings))
          {
            tokens.DiscardIncludingWhitespace();
            features->push_back(PropertyIdentifier {propertyId});
            break;
          }

          // Properties we don't recognise, but that are legal.
          if (auto name = ConsumeCustomIdent(tokens))
          {
            features->push_back(CustomIdentifier {CSSOMStringAtom {*name}});
            break;
          }

          return null;
        }
      }

      // This is a comma separated list
      if (!tokens.IsAtEnd() && !ConsumeComma(tokens))
      {
        return null;
      }
    }

    return WillChange {krys::move(features)};
  }
}

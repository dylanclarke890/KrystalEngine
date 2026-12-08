// Copyright 2015 The Chromium Authors. All rights reserved.
// Copyright (C) 2016-2022 Apple Inc. All rights reserved.
// Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParser.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/CSSOM/ParsedPropertyList.hpp"
#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Internals/ParserFastPaths.hpp"
#include "Krystal.Web/Css/Internals/Rules/RuleType.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Css/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/UI/InternalAutoBase.hpp"
#include "Krystal.Web/Css/Values/Keywords/GlobalKeyword.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Variables/PendingSubstitution.hpp"
#include "Krystal.Web/Css/Variables/VariableParser.hpp"
#include "Krystal.Web/Css/Variables/VariableReference.hpp"

namespace krys::web::css
{
  namespace
  {
    // The <declaration-list> inside of <keyframe-block> accepts any CSS property except those defined in this
    // specification, but does accept the animation-timing-function property and interprets it specially.
    // https://drafts.csswg.org/css-animations-1/#keyframes
    KRYS_NODISCARD bool IsAllowedInKeyframe(PropertyId property) noexcept
    {
      switch (property)
      {
        case PropertyId::Animation:
        case PropertyId::AnimationDelay:
        case PropertyId::AnimationDirection:
        case PropertyId::AnimationDuration:
        case PropertyId::AnimationFillMode:
        case PropertyId::AnimationIterationCount:
        case PropertyId::AnimationName:
        case PropertyId::AnimationPlayState:      return false;
        default:                                  return true;
      }
    }

    KRYS_NODISCARD bool IsAllowedInPositionTry(PropertyId property) noexcept
    {
      return IsInsetProperty(property) || IsMarginProperty(property) || IsSizingProperty(property)
             || property == PropertyId::AlignSelf || property == PropertyId::JustifySelf
             || property == PropertyId::PlaceSelf || property == PropertyId::PositionAnchor
             || property == PropertyId::PositionArea;
    }

    /// @brief Parses @p tokens as a value of the longhand @p state is for, or a CSS-wide keyword.
    KRYS_NODISCARD Maybe<Property> ParseLonghand(TokenRange tokens, PropertyParserState &state) noexcept
    {
      if (auto keyword = PropertyParser::ParseGlobalKeyword(tokens))
      {
        return Property(state.CurrentProperty, *keyword);
      }

      auto property = PropertyParsing::ParseStylePropertyLonghand(tokens, state.CurrentProperty, state);
      if (!tokens.IsAtEnd())
      {
        return null;
      }
      return property;
    }

    /// @brief Parses @p tokens as a value of the shorthand @p state is for, or a CSS-wide keyword.
    /// @return Whether it parsed; if not, @p properties is as it was.
    KRYS_NODISCARD bool ParseShorthand(TokenRange tokens, PropertyParserState &state,
                                       ParsedPropertyList &properties) noexcept
    {
      PropertyParserResult result {.ParsedProperties = properties, .State = state};
      if (auto keyword = PropertyParser::ParseGlobalKeyword(tokens))
      {
        result.AddToAllLonghands(*keyword);
        return true;
      }

      auto originalSize = properties.size();
      if (PropertyParsing::ParseStylePropertyShorthand(tokens, state.CurrentProperty, state, result)
          && tokens.IsAtEnd())
      {
        return true;
      }

      // It may have added some longhands before it failed.
      properties.erase(properties.begin() + originalSize, properties.end());
      return false;
    }

    KRYS_NODISCARD bool ParseInternalAutoBase(TokenRange tokens, const PropertyParserState &state,
                                              ParsedPropertyList &properties) noexcept;

    /// @return Whether @p tokens parsed; if not, @p properties is as it was.
    KRYS_NODISCARD bool ParseStyleProperty(TokenRange tokens, PropertyParserState state,
                                           ParsedPropertyList &properties) noexcept
    {
      if (ParseInternalAutoBase(tokens, state, properties))
      {
        return true;
      }

      if (IsShorthand(state.CurrentProperty))
      {
        if (ParseShorthand(tokens, state, properties))
        {
          return true;
        }
      }
      else if (auto property = ParseLonghand(tokens, state))
      {
        property->SetImportant(state.Important);
        properties.push_back(krys::move(*property));
        return true;
      }

      if (!VariableParser::ContainsValidVariableReferences(tokens, state.Context))
      {
        return false;
      }

      auto reference = VariableReference::Create(tokens, state.Context);
      if (IsShorthand(state.CurrentProperty))
      {
        PropertyParserResult {.ParsedProperties = properties, .State = state}.AddToAllLonghands(
          PendingSubstitution::Create(state.CurrentProperty, krys::move(reference)));
      }
      else
      {
        properties.push_back(Property(state.CurrentProperty, krys::move(reference), state.Important));
      }
      return true;
    }

    // -internal-auto-base() = -internal-auto-base( <auto value>, <base value> )
    bool ParseInternalAutoBase(TokenRange tokens, const PropertyParserState &state,
                               ParsedPropertyList &properties) noexcept
    {
      if (!state.Context.cssInternalAutoBaseParsingEnabled
          || tokens.Peek().FunctionId() != ValueId::InternalAutoBase)
      {
        return false;
      }

      auto arguments = parse_property::ConsumeFunction(tokens);
      if (!tokens.IsAtEnd())
      {
        return false;
      }

      ParsedPropertyList autoProperties;
      auto autoValue = parse_property::ConsumeArgument(arguments, 0uz);
      if (!autoValue || !ParseStyleProperty(*autoValue, state, autoProperties))
      {
        return false;
      }

      ParsedPropertyList baseProperties;
      auto baseValue = parse_property::ConsumeArgument(arguments, 1uz);
      if (!baseValue || !ParseStyleProperty(*baseValue, state, baseProperties))
      {
        return false;
      }

      if (autoProperties.size() != baseProperties.size())
      {
        return false;
      }

      for (auto i = 0uz; i < autoProperties.size(); ++i)
      {
        properties.push_back(
          autoProperties[i].WithValue(InternalAutoBase::Create(autoProperties[i], baseProperties[i])));
      }
      return true;
    }
  }

  bool PropertyParser::ParseValue(PropertyId property, IsImportant important, TokenRange tokens,
                                  const ParserContext &context, ParsedPropertyList &properties,
                                  RuleType ruleType) noexcept
  {
    if (ruleType == RuleType::Keyframe && !IsAllowedInKeyframe(property))
    {
      return false;
    }

    // Per spec, !important is not allowed in @position-try and makes the whole declaration invalid.
    if (ruleType == RuleType::PositionTry
        && (important == IsImportant::Yes || !IsAllowedInPositionTry(property)))
    {
      return false;
    }

    tokens.DiscardWhitespace();
    return ParseStyleProperty(tokens,
                              {
                                .Context = context,
                                .CurrentRule = ruleType,
                                .CurrentProperty = property,
                                .Important = important,
                              },
                              properties);
  }

  Maybe<Property> PropertyParser::ParseStylePropertyLonghand(PropertyId property, const CSSOMString &string,
                                                             const ParserContext &context) noexcept
  {
    krys_debug_assert(!IsShorthand(property));

    if (string.empty())
    {
      return null;
    }

    PropertyParserState state {.Context = context, .CurrentProperty = property};
    if (auto value = ParserFastPaths::MaybeParseValue(property, string, state))
    {
      return value;
    }

    InputStream inputStream {string};
    Tokenizer tokenizer(inputStream);
    std::ignore = tokenizer.PumpTokenizer();
    return ParseStylePropertyLonghand(property, tokenizer.Tokens(), context);
  }

  Maybe<Property> PropertyParser::ParseStylePropertyLonghand(PropertyId property, TokenRange tokens,
                                                             const ParserContext &context) noexcept
  {
    krys_debug_assert(!IsShorthand(property));

    tokens.DiscardWhitespace();
    PropertyParserState state {.Context = context, .CurrentProperty = property};
    return ParseLonghand(tokens, state);
  }

  Maybe<GlobalKeyword> PropertyParser::ParseGlobalKeyword(TokenRange tokens) noexcept
  {
    auto keyword = tokens.ConsumeIncludingWhitespace().ValueId();
    return tokens.IsAtEnd() ? FromValueId<GlobalKeyword>(keyword) : null;
  }
}

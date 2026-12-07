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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Overflow/OverflowParsing.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Specified/BlockEllipsis.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Specified/MaximumLines.hpp"
#include "Krystal.Web/Css/Modules/Overflow/Specified/ScrollbarGutter.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValue.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"

namespace krys::web::css::parse_property
{
  bool ConsumeOverflowShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                PropertyParserResult &result) noexcept
  {
    ValueId xValueId = tokens.Consume().ValueId();
    tokens.DiscardWhitespace();

    if (!PropertyParsing::IsKeywordValidForStyleProperty(PropertyId::OverflowY, xValueId, state))
    {
      return false;
    }

    ValueId yValueId;
    if (tokens.IsAtEnd())
    {
      yValueId = xValueId;
    }
    else
    {
      yValueId = tokens.Consume().ValueId();
      tokens.DiscardWhitespace();
    }

    if (!PropertyParsing::IsKeywordValidForStyleProperty(PropertyId::OverflowY, yValueId, state))
    {
      return false;
    }

    if (!tokens.IsAtEnd())
    {
      return false;
    }

    result.AddPropertyForCurrentShorthand(
      state, PropertyId::OverflowX, PropertyParsing::CreateKeywordValue(PropertyId::OverflowX, xValueId));
    result.AddPropertyForCurrentShorthand(
      state, PropertyId::OverflowY, PropertyParsing::CreateKeywordValue(PropertyId::OverflowY, yValueId));

    return true;
  }

  bool ConsumeLineClampShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                 PropertyParserResult &result) noexcept
  {
    if (tokens.Peek().ValueId() == ValueId::None)
    {
      // Sets max-lines to none, continue to auto, and block-ellipsis to none.
      result.AddPropertyForCurrentShorthand(
        state, PropertyId::MaxLines,
        TypedValue<css::specified::MaximumLines>::Create(css::specified::MaximumLines {keywords::None {}}));
      result.AddPropertyForCurrentShorthand(
        state, PropertyId::Continue,
        PropertyParsing::CreateKeywordValue(PropertyId::Continue, ValueId::Auto));
      result.AddPropertyForCurrentShorthand(
        state, PropertyId::BlockEllipsis,
        TypedValue<css::specified::BlockEllipsis>::Create(keywords::None {}));

      DiscardIdent(tokens);

      return tokens.IsAtEnd();
    }

    RefPtr<Value> maxLines;
    RefPtr<Value> blockEllipsis;

    for (size_t propertiesParsed = 0uz; propertiesParsed < 2uz && !tokens.IsAtEnd(); ++propertiesParsed)
    {
      if (!maxLines && (maxLines = ConsumeTypedValue<css::specified::MaximumLines>(tokens, state)))
      {
        continue;
      }

      if (!blockEllipsis && (blockEllipsis = ConsumeTypedValue<css::specified::BlockEllipsis>(tokens, state)))
      {
        continue;
      }

      // There has to be at least one valid longhand.
      return false;
    }

    if (!blockEllipsis)
    {
      blockEllipsis = TypedValue<css::specified::BlockEllipsis>::Create(keywords::Auto {});
    }

    if (!maxLines)
    {
      maxLines =
        TypedValue<css::specified::MaximumLines>::Create(css::specified::MaximumLines {keywords::None {}});
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::MaxLines, krys::move(maxLines));
    result.AddPropertyForCurrentShorthand(
      state, PropertyId::Continue,
      PropertyParsing::CreateKeywordValue(PropertyId::Continue, ValueId::Discard));
    result.AddPropertyForCurrentShorthand(state, PropertyId::BlockEllipsis, krys::move(blockEllipsis));
    return tokens.IsAtEnd();
  }

  RefPtr<Value> ConsumeScrollbarGutter(TokenRange &tokens, PropertyParserState &) noexcept
  {
    using css::specified::ScrollbarGutter;
    if (ConsumeIdentRaw<ValueId::Auto>(tokens))
    {
      return TypedValue<ScrollbarGutter>::Create(ScrollbarGutter {keywords::Auto {}});
    }

    // stable && both-edges?
    bool stable = false;
    bool bothEdges = false;
    while (!tokens.IsAtEnd())
    {
      if (!stable && ConsumeIdentRaw<ValueId::Stable>(tokens))
      {
        stable = true;
      }
      else if (!bothEdges && ConsumeIdentRaw<ValueId::BothEdges>(tokens))
      {
        bothEdges = true;
      }
      else
      {
        break;
      }
    }
    if (!stable)
    {
      return nullptr;
    }
    if (!bothEdges)
    {
      return TypedValue<ScrollbarGutter>::Create(ScrollbarGutter {keywords::Stable {}});
    }
    return TypedValue<ScrollbarGutter>::Create(
      ScrollbarGutter {SpaceSeparatedTuple {keywords::Stable {}, keywords::BothEdges {}}});
  }
}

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

#include "Krystal.Web/Css/Modules/Box/BoxParsing.hpp"
#include "Krystal.Web/Css/Modules/Box/Specified/MarginEdge.hpp"
#include "Krystal.Web/Css/Modules/Box/Specified/MarginTrim.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserOptions.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Css/Values/ValueListBuilder.hpp"
#include "Krystal.Web/Css/Values/ValuePool.hpp"

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumeMarginEdge(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::MarginEdge;
    auto edge = MetaConsumer<keywords::Auto, css::specified::LengthPercentage<AllUnzoomed>>::Consume(
      tokens, state, {},
      {.AnchorSizePolicy = AllowAnchorSize(true), .UnitlessZeroLength = AllowUnitlessZero(true)},
      [](auto value) -> RefPtr<Value>
      { return TypedValue<MarginEdge>::Create(MarginEdge {krys::move(value)}); });
    return edge ? *edge : nullptr;
  }

  RefPtr<Value> ConsumeMarginTrim(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'margin-trim'> = none | [ block || inline ] | [ block-start || inline-start || block-end || inline-end
    // ]
    // https://drafts.csswg.org/css-box-4/#margin-trim
    using css::specified::MarginTrim;
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return TypedValue<MarginTrim>::Create(MarginTrim {keywords::None {}});
    }

    css::specified::MarginTrimAxes axes;
    if (ConsumeAnyOrder(tokens, state, axes.Block, axes.Inline))
    {
      return TypedValue<MarginTrim>::Create(MarginTrim {krys::move(axes)});
    }

    css::specified::MarginTrimSides sides;
    if (!ConsumeAnyOrder(tokens, state, sides.BlockStart, sides.InlineStart, sides.BlockEnd, sides.InlineEnd))
    {
      return nullptr;
    }

    // Both sides of an axis are the axis.
    bool block = sides.BlockStart && sides.BlockEnd;
    bool inlineAxis = sides.InlineStart && sides.InlineEnd;
    bool anyBlock = sides.BlockStart || sides.BlockEnd;
    bool anyInline = sides.InlineStart || sides.InlineEnd;
    if ((block || !anyBlock) && (inlineAxis || !anyInline))
    {
      if (block)
      {
        axes.Block = keywords::Block {};
      }
      if (inlineAxis)
      {
        axes.Inline = keywords::Inline {};
      }
      return TypedValue<MarginTrim>::Create(MarginTrim {krys::move(axes)});
    }
    return TypedValue<MarginTrim>::Create(MarginTrim {krys::move(sides)});
  }
}

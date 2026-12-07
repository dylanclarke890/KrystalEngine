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

#include "Krystal.Web/Css/Modules/FillStroke/FillStrokeParsing.hpp"
#include "Krystal.Web/Css/Modules/FillStroke/Specified/StrokeLength.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/LengthPercentageDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/TypedValueDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Css/Values/ValueListBuilder.hpp"

namespace krys::web::css::parse_property
{
  RefPtr<Value> ConsumeStrokeDasharray(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'stroke-dasharray'> = none | [ [ <length-percentage> | <number> ]+ ]#
    // https://drafts.csswg.org/fill-stroke-3/#propdef-stroke-dasharray

    using css::specified::StrokeDasharray;
    using Dash = css::specified::StrokeLength<NonNegative>;

    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return TypedValue<StrokeDasharray>::Create(StrokeDasharray {keywords::None {}});
    }

    CommaSeparatedList<Dash> dashes;
    do
    {
      // FIXME: Figure out and document why overrideParserMode is explicitly set to HTMLStandardMode here or
      // remove the special case.
      Maybe<Dash> dash = MetaConsumer<css::specified::LengthPercentage<NonNegative>>::Consume(
        tokens, state, {},
        {
          .UnitlessZeroLength = AllowUnitlessZero::No,
          .OverrideParserMode = ParserMode::HTMLStandard,
        },
        [](auto value) { return Dash {krys::move(value)}; });
      if (!dash)
      {
        dash = MetaConsumer<css::specified::Number<NonNegative>>::Consume(
          tokens, state, {}, {}, [](auto value) { return Dash {krys::move(value)}; });
      }

      if (!dash || (ConsumeComma(tokens) && tokens.IsAtEnd()))
      {
        return nullptr;
      }

      dashes.Value.push_back(krys::move(*dash));
    } while (!tokens.IsAtEnd());

    return TypedValue<StrokeDasharray>::Create(StrokeDasharray {krys::move(dashes)});
  }
}

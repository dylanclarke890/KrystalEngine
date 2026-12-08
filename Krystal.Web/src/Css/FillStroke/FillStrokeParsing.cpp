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

#include "Krystal.Web/Css/FillStroke/FillStrokeParsing.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/FillStroke/Specified/StrokeDasharray.hpp"
#include "Krystal.Web/Css/FillStroke/Specified/StrokeLength.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::parse_property
{
  Maybe<css::specified::StrokeDasharray> ConsumeStrokeDasharray(TokenRange &tokens,
                                                                PropertyParserState &state) noexcept
  {
    // <'stroke-dasharray'> = none | [ [ <length-percentage> | <number> ]+ ]#
    // https://drafts.csswg.org/fill-stroke-3/#propdef-stroke-dasharray

    using css::specified::StrokeDasharray;
    using Dash = css::specified::StrokeLength<NonNegative>;

    if (ConsumeIdent<ValueId::None>(tokens))
    {
      return StrokeDasharray {keywords::None {}};
    }

    CommaSeparated<SmallList<Dash, 0>> dashes;
    do
    {
      // FIXME: Figure out and document why overrideParserMode is explicitly set to HTMLStandardMode here or
      // remove the special case.
      Maybe<Dash> dash;
      if (auto length = Parse<css::specified::LengthPercentage<NonNegative>>(
            tokens, state,
            {.AllowUnitlessZeroLength = false, .OverrideParserMode = ParserMode::HTMLStandard}))
      {
        dash = Dash {krys::move(*length)};
      }
      else if (auto number = Parse<css::specified::Number<NonNegative>>(tokens, state))
      {
        dash = Dash {krys::move(*number)};
      }

      if (!dash || (ConsumeComma(tokens) && tokens.IsAtEnd()))
      {
        return null;
      }

      dashes->push_back(krys::move(*dash));
    } while (!tokens.IsAtEnd());

    return StrokeDasharray {krys::move(dashes)};
  }
}

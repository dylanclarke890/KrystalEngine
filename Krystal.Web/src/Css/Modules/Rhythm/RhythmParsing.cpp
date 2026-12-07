/*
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

#include "Krystal.Web/Css/Modules/Rhythm/RhythmParsing.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveLength.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveLength.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"

namespace krys::web::css::parse_property
{
  bool ConsumeBlockStepShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                 PropertyParserResult &result) noexcept
  {
    // https://drafts.csswg.org/css-rhythm/#block-step
    RefPtr<Value> size;
    RefPtr<Value> insert;
    RefPtr<Value> align;
    RefPtr<Value> round;

    for (size_t propertiesParsed = 0uz; propertiesParsed < 4uz && !tokens.IsAtEnd(); ++propertiesParsed)
    {
      if (!size && (size = ToValue(ConsumePrimitiveLengthOrKeyword<keywords::None>(tokens, state))))
      {
        continue;
      }

      if (!insert && (insert = PropertyParsing::ConsumeBlockStepInsert(tokens)))
      {
        continue;
      }

      if (!align && (align = PropertyParsing::ConsumeBlockStepAlign(tokens)))
      {
        continue;
      }

      if (!round && (round = PropertyParsing::ConsumeBlockStepRound(tokens)))
      {
        continue;
      }

      // There has to be at least one valid longhand.
      return false;
    }

    if (!tokens.IsAtEnd())
    {
      return false;
    }

    // Fill in default values if one was missing.
    if (!size)
    {
      using Size = css::specified::PrimitiveLengthOrKeyword<NonNegative, keywords::None>;
      size = TypedValue<Size>::Create(keywords::None {});
    }

    if (!insert)
    {
      insert = PropertyParsing::CreateKeywordValue(PropertyId::BlockStepInsert, ValueId::MarginBox);
    }

    if (!align)
    {
      align = PropertyParsing::CreateKeywordValue(PropertyId::BlockStepAlign, ValueId::Auto);
    }

    if (!round)
    {
      round = PropertyParsing::CreateKeywordValue(PropertyId::BlockStepRound, ValueId::Up);
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::BlockStepSize, krys::move(size));
    result.AddPropertyForCurrentShorthand(state, PropertyId::BlockStepInsert, krys::move(insert));
    result.AddPropertyForCurrentShorthand(state, PropertyId::BlockStepAlign, krys::move(align));
    result.AddPropertyForCurrentShorthand(state, PropertyId::BlockStepRound, krys::move(round));

    return true;
  }
}

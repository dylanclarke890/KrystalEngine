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

#include "Krystal.Web/Css/Modules/Inline/InlineParsing.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Inline/Specified/InitialLetter.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Pairs.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValuePair.hpp"

namespace krys::web::css::parse_property
{
  KRYS_NODISCARD static RefPtr<Value> ConsumeTextEdge(TokenRange &range) noexcept
  {
    // <text-edge> = [ text | cap | ex | ideographic | ideographic-ink ]
    //               [ text | alphabetic | ideographic | ideographic-ink ]?
    // https://drafts.csswg.org/css-inline-3/#typedef-text-edge

    auto firstValue =
      ConsumeIdent<ValueId::Text, ValueId::Cap, ValueId::Ex, ValueId::Ideographic, ValueId::IdeographicInk>(
        range);
    if (!firstValue)
    {
      return nullptr;
    }

    auto secondValue =
      ConsumeIdent<ValueId::Text, ValueId::Alphabetic, ValueId::Ideographic, ValueId::IdeographicInk>(range);

    // https://drafts.csswg.org/css-inline-3/#text-edges
    // "If only one value is specified, both edges are assigned that same keyword if possible; else text is
    // assumed as the missing value."
    auto shouldSerialiseSecondValue = [&]()
    {
      if (!secondValue)
      {
        return false;
      }

      if (firstValue->ValueId() == ValueId::Cap || firstValue->ValueId() == ValueId::Ex)
      {
        return secondValue->ValueId() != ValueId::Text;
      }

      return firstValue->ValueId() != secondValue->ValueId();
    }();

    if (!shouldSerialiseSecondValue)
    {
      return firstValue;
    }

    return ValuePair::Create(krys::move(firstValue), krys::move(secondValue));
  }

  RefPtr<Value> ConsumeLineFitEdge(TokenRange &tokens, PropertyParserState &) noexcept
  {
    // <'line-fit-edge'> = leading | <text-edge>
    // https://drafts.csswg.org/css-inline-3/#propdef-line-fit-edge

    if (tokens.Peek().ValueId() == ValueId::Leading)
    {
      return ConsumeIdent(tokens);
    }

    return ConsumeTextEdge(tokens);
  }

  RefPtr<Value> ConsumeTextBoxEdge(TokenRange &tokens, PropertyParserState &) noexcept
  {
    // <'text-box-edge'> = auto | <text-edge>
    // https://drafts.csswg.org/css-inline-3/#propdef-text-box-edge

    if (tokens.Peek().ValueId() == ValueId::Auto)
    {
      return ConsumeIdent(tokens);
    }

    return ConsumeTextEdge(tokens);
  }

  bool ConsumeTextBoxShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                               PropertyParserResult &result) noexcept
  {
    if (tokens.Peek().ValueId() == ValueId::Normal)
    {
      // if the single keyword normal is specified, it sets text-box-trim to none and text-box-edge to auto.
      result.AddPropertyForCurrentShorthand(state, PropertyId::TextBoxTrim,
                                            PrimitiveValue::Create(ValueId::None));
      result.AddPropertyForCurrentShorthand(state, PropertyId::TextBoxEdge,
                                            PrimitiveValue::Create(ValueId::Auto));

      DiscardIdent(tokens);
      return tokens.IsAtEnd();
    }

    RefPtr<Value> textBoxTrim;
    RefPtr<Value> textBoxEdge;

    for (size_t propertiesParsed = 0uz; propertiesParsed < 2uz && !tokens.IsAtEnd(); ++propertiesParsed)
    {
      if (!textBoxTrim && (textBoxTrim = PropertyParsing::ConsumeTextBoxTrim(tokens)))
      {
        continue;
      }

      if (!textBoxEdge && (textBoxEdge = ConsumeTextBoxEdge(tokens, state)))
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

    // Omitting the text-box-edge value sets it to auto (the initial value)
    if (!textBoxEdge)
    {
      textBoxEdge = PrimitiveValue::Create(ValueId::Auto);
    }

    // Omitting the text-box-trim value sets it to both (not the initial value)
    if (!textBoxTrim)
    {
      textBoxTrim = PrimitiveValue::Create(ValueId::TrimBoth);
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::TextBoxTrim, krys::move(textBoxTrim));
    result.AddPropertyForCurrentShorthand(state, PropertyId::TextBoxEdge, krys::move(textBoxEdge));

    return true;
  }

  RefPtr<Value> ConsumeInitialLetter(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::InitialLetter;
    if (ConsumeIdentRaw<ValueId::Normal>(tokens))
    {
      return TypedValue<InitialLetter>::Create(InitialLetter {keywords::Normal {}});
    }
    using Number = css::specified::Number<NonNegative, float>;
    auto sizeAndSink = ConsumeOneOrTwo<MinimallySerialisingSpaceSeparatedPair<Number>, Number>(tokens, state);
    if (!sizeAndSink)
    {
      return nullptr;
    }
    return TypedValue<InitialLetter>::Create(InitialLetter {krys::move(*sizeAndSink)});
  }
}

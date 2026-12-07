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
#include "Krystal.Web/Css/Modules/Inline/Specified/LineBoxContain.hpp"
#include "Krystal.Web/Css/Modules/Inline/Specified/TextEdge.hpp"
#include "Krystal.Web/Css/Modules/Inline/Specified/VerticalAlign.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserMode.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/AnyOrder.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/KeywordDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/NumberDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Pairs.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Specified.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"

namespace krys::web::css::parse_property
{
  KRYS_NODISCARD static Maybe<css::specified::TextEdge> ConsumeTextEdge(TokenRange &tokens,
                                                                        PropertyParserState &state) noexcept
  {
    // <text-edge> = [ text | cap | ex | ideographic | ideographic-ink ]
    //               [ text | alphabetic | ideographic | ideographic-ink ]?
    // https://drafts.csswg.org/css-inline-3/#typedef-text-edge

    auto over = MetaConsumer<keywords::Text, keywords::Cap, keywords::Ex, keywords::Ideographic,
                             keywords::IdeographicInk>::Consume(tokens, state);
    if (!over)
    {
      return null;
    }

    css::specified::TextEdge edge {.Over = krys::move(*over)};
    auto under = MetaConsumer<keywords::Text, keywords::Alphabetic, keywords::Ideographic,
                              keywords::IdeographicInk>::Consume(tokens, state);
    if (!under)
    {
      return edge;
    }

    // https://drafts.csswg.org/css-inline-3/#text-edges
    // "If only one value is specified, both edges are assigned that same keyword if possible; else text is
    // assumed as the missing value."
    auto overKeyword = krys::SwitchOn(edge.Over, [](auto keyword) { return keyword.Value; });
    auto underKeyword = krys::SwitchOn(*under, [](auto keyword) { return keyword.Value; });
    auto implied = overKeyword == ValueId::Cap || overKeyword == ValueId::Ex ? ValueId::Text : overKeyword;
    if (underKeyword != implied)
    {
      edge.Under = krys::move(*under);
    }
    return edge;
  }

  Maybe<css::specified::LineFitEdge> ConsumeLineFitEdge(TokenRange &tokens,
                                                        PropertyParserState &state) noexcept
  {
    // <'line-fit-edge'> = leading | <text-edge>
    // https://drafts.csswg.org/css-inline-3/#propdef-line-fit-edge
    using css::specified::LineFitEdge;
    if (ConsumeIdentRaw<ValueId::Leading>(tokens))
    {
      return LineFitEdge {keywords::Leading {}};
    }
    if (auto edge = ConsumeTextEdge(tokens, state))
    {
      return LineFitEdge {krys::move(*edge)};
    }
    return null;
  }

  Maybe<css::specified::TextBoxEdge> ConsumeTextBoxEdge(TokenRange &tokens,
                                                        PropertyParserState &state) noexcept
  {
    // <'text-box-edge'> = auto | <text-edge>
    // https://drafts.csswg.org/css-inline-3/#propdef-text-box-edge
    using css::specified::TextBoxEdge;
    if (ConsumeIdentRaw<ValueId::Auto>(tokens))
    {
      return TextBoxEdge {keywords::Auto {}};
    }
    if (auto edge = ConsumeTextEdge(tokens, state))
    {
      return TextBoxEdge {krys::move(*edge)};
    }
    return null;
  }

  bool ConsumeTextBoxShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                               PropertyParserResult &result) noexcept
  {
    if (tokens.Peek().ValueId() == ValueId::Normal)
    {
      // if the single keyword normal is specified, it sets text-box-trim to none and text-box-edge to auto.
      result.AddPropertyForCurrentShorthand(
        state, PropertyId::TextBoxTrim,
        PropertyParsing::CreateKeywordValue(PropertyId::TextBoxTrim, ValueId::None));
      result.AddPropertyForCurrentShorthand(
        state, PropertyId::TextBoxEdge,
        TypedValue<css::specified::TextBoxEdge>::Create(css::specified::TextBoxEdge {keywords::Auto {}}));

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

      if (!textBoxEdge && (textBoxEdge = ToValue(ConsumeTextBoxEdge(tokens, state))))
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
      textBoxEdge =
        TypedValue<css::specified::TextBoxEdge>::Create(css::specified::TextBoxEdge {keywords::Auto {}});
    }

    // Omitting the text-box-trim value sets it to both (not the initial value)
    if (!textBoxTrim)
    {
      textBoxTrim = PropertyParsing::CreateKeywordValue(PropertyId::TextBoxTrim, ValueId::TrimBoth);
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::TextBoxTrim, krys::move(textBoxTrim));
    result.AddPropertyForCurrentShorthand(state, PropertyId::TextBoxEdge, krys::move(textBoxEdge));

    return true;
  }

  Maybe<css::specified::InitialLetter> ConsumeInitialLetter(TokenRange &tokens,
                                                            PropertyParserState &state) noexcept
  {
    using css::specified::InitialLetter;
    if (ConsumeIdentRaw<ValueId::Normal>(tokens))
    {
      return InitialLetter {keywords::Normal {}};
    }
    using Number = css::specified::Number<NonNegative, float>;
    auto sizeAndSink = ConsumeOneOrTwo<MinimallySerialisingSpaceSeparatedPair<Number>, Number>(tokens, state);
    if (!sizeAndSink)
    {
      return null;
    }
    return InitialLetter {krys::move(*sizeAndSink)};
  }
}

namespace krys::web::css::parse_property
{
  Maybe<css::specified::VerticalAlign> ConsumeVerticalAlign(TokenRange &tokens,
                                                            PropertyParserState &state) noexcept
  {
    if (tokens.Peek().ValueId() == ValueId::InternalBaselineMiddle && !IsUASheetBehavior(state.Context.Mode))
    {
      return null;
    }
    return ConsumeSpecified<css::specified::VerticalAlign>(tokens, state);
  }
}

namespace krys::web::css::parse_property
{
  Maybe<css::specified::LineBoxContain> ConsumeLineBoxContain(TokenRange &tokens,
                                                              PropertyParserState &state) noexcept
  {
    using css::specified::LineBoxContain;
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return LineBoxContain {keywords::None {}};
    }

    css::specified::LineBoxContainKeywords combination;
    if (!ConsumeAnyOrder(tokens, state, combination.Block, combination.Inline, combination.Font,
                         combination.Glyphs, combination.Replaced, combination.InlineBox,
                         combination.InitialLetter))
    {
      return null;
    }
    return LineBoxContain {krys::move(combination)};
  }
}

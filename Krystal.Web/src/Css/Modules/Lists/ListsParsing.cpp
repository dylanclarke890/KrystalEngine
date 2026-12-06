/*
 * Copyright (C) 2016-2022 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/Lists/ListsParsing.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/CounterStyles/CounterStylesParsing.hpp"
#include "Krystal.Web/Css/Modules/Lists/Specified/CounterDirectives.hpp"
#include "Krystal.Web/Css/Modules/Lists/Specified/ListStyleType.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/IntegerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumerDefinitions.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/String.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Css/Values/ValueListBuilder.hpp"

namespace krys::web::css::parse_property
{
  KRYS_NODISCARD static RefPtr<Value> ConsumeCounter(TokenRange &range, PropertyParserState &state,
                                                     int defaultValue) noexcept
  {
    using css::specified::CounterDirectives;
    if (ConsumeIdentRaw<ValueId::None>(range))
    {
      return TypedValue<CounterDirectives>::Create(CounterDirectives {keywords::None {}});
    }

    SpaceSeparatedList<css::specified::CounterDirective> directives;
    do
    {
      auto name = ConsumeCustomIdentRaw(range);
      if (!name)
      {
        return nullptr;
      }

      auto value = MetaConsumer<css::specified::Integer<>>::Consume(range, state);
      directives.Value.push_back(css::specified::CounterDirective {
        .Name = CustomIdentifier {CSSOMStringAtom {*name}},
        .Value = value ? krys::move(*value) : css::specified::Integer<> {css::IntegerRaw<> {defaultValue}},
      });
    } while (!range.IsAtEnd());

    return TypedValue<CounterDirectives>::Create(CounterDirectives {krys::move(directives)});
  }

  RefPtr<Value> ConsumeCounterReset(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'counter-reset'> = [ <counter-name> <integer>? | <reversed-counter-name> <integer>? ]+ | none
    // https://drafts.csswg.org/css-lists/#propdef-counter-reset

    // FIXME: Implement support for `reversed-counter-name`.

    return ConsumeCounter(tokens, state, 0);
  }

  RefPtr<Value> ConsumeCounterIncrement(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'counter-increment'> = [ <counter-name> <integer>? ]+ | none
    // https://drafts.csswg.org/css-lists/#propdef-counter-increment

    return ConsumeCounter(tokens, state, 1);
  }

  RefPtr<Value> ConsumeCounterSet(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    // <'counter-set'> = [ <counter-name> <integer>? ]+ | none
    // https://drafts.csswg.org/css-lists/#propdef-counter-set

    return ConsumeCounter(tokens, state, 0);
  }

  bool ConsumeListStyleShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                 PropertyParserResult &result) noexcept
  {
    RefPtr<Value> position;
    RefPtr<Value> image;
    RefPtr<Value> type;
    unsigned noneCount = 0;

    while (!tokens.IsAtEnd())
    {
      if (tokens.Peek().ValueId() == ValueId::None)
      {
        ++noneCount;
        DiscardIdent(tokens);
        continue;
      }

      if (!position
          && (position =
                PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::ListStylePosition, state)))
      {
        continue;
      }

      if (!image
          && (image = PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::ListStyleImage, state)))
      {
        continue;
      }

      if (!type
          && (type = PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::ListStyleType, state)))
      {
        continue;
      }

      return false;
    }

    if (noneCount > (static_cast<size_t>(!image + !type)))
    {
      return false;
    }

    if (noneCount == 2uz)
    {
      // Using implicit none for list-style-image is how we serialize "none" instead of "none none".
      image = nullptr;
      type =
        TypedValue<css::specified::ListStyleType>::Create(css::specified::ListStyleType {keywords::None {}});
    }
    else if (noneCount == 1uz)
    {
      // Use implicit none for list-style-image, but non-implicit for type.
      if (!type)
      {
        type = TypedValue<css::specified::ListStyleType>::Create(
          css::specified::ListStyleType {keywords::None {}});
      }
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::ListStylePosition, krys::move(position));
    result.AddPropertyForCurrentShorthand(state, PropertyId::ListStyleImage, krys::move(image));
    result.AddPropertyForCurrentShorthand(state, PropertyId::ListStyleType, krys::move(type));

    return tokens.IsAtEnd();
  }

  RefPtr<Value> ConsumeListStyleType(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    using css::specified::ListStyleType;
    if (ConsumeIdentRaw<ValueId::None>(tokens))
    {
      return TypedValue<ListStyleType>::Create(ListStyleType {keywords::None {}});
    }
    if (tokens.Peek().Type() == TokenType::String)
    {
      return TypedValue<ListStyleType>::Create(ListStyleType {CSSOMStringAtom {ConsumeStringRaw(tokens)}});
    }
    if (auto style = ConsumeCounterStyle(tokens, state))
    {
      return TypedValue<ListStyleType>::Create(
        ListStyleType {CustomIdentifier {CSSOMStringAtom {Downcast<PrimitiveValue>(*style).StringValue()}}});
    }
    return nullptr;
  }
}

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

#include "Krystal.Web/Css/Lists/ListsParsing.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/CounterStyles/CounterStylesParsing.hpp"
#include "Krystal.Web/Css/Lists/Specified/CounterDirectives.hpp"
#include "Krystal.Web/Css/Lists/Specified/ListStyleType.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/ShorthandResult.hpp"
#include "Krystal.Web/Css/Values/Parsing/String.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::parse_property
{
  KRYS_NODISCARD static Maybe<css::specified::CounterDirectives>
    ConsumeCounter(TokenRange &range, PropertyParserState &state, int defaultValue) noexcept
  {
    using css::specified::CounterDirectives;
    if (ConsumeIdent<ValueId::None>(range))
    {
      return CounterDirectives {keywords::None {}};
    }

    SpaceSeparated<SmallList<css::specified::CounterDirective, 0>> directives;
    do
    {
      auto name = ConsumeCustomIdent(range);
      if (!name)
      {
        return null;
      }

      auto value = Parse<css::specified::Integer<>>(range, state);
      directives->push_back(css::specified::CounterDirective {
        .Name = CustomIdentifier {CSSOMStringAtom {*name}},
        .Value =
          value ? krys::move(*value) : css::specified::Integer<> {css::IntegerLiteral<> {defaultValue}},
      });
    } while (!range.IsAtEnd());

    return CounterDirectives {krys::move(directives)};
  }

  Maybe<css::specified::CounterDirectives> ConsumeCounterReset(TokenRange &tokens,
                                                               PropertyParserState &state) noexcept
  {
    // <'counter-reset'> = [ <counter-name> <integer>? | <reversed-counter-name> <integer>? ]+ | none
    // https://drafts.csswg.org/css-lists/#propdef-counter-reset

    // FIXME: Implement support for `reversed-counter-name`.

    return ConsumeCounter(tokens, state, 0);
  }

  Maybe<css::specified::CounterDirectives> ConsumeCounterIncrement(TokenRange &tokens,
                                                                   PropertyParserState &state) noexcept
  {
    // <'counter-increment'> = [ <counter-name> <integer>? ]+ | none
    // https://drafts.csswg.org/css-lists/#propdef-counter-increment

    return ConsumeCounter(tokens, state, 1);
  }

  Maybe<css::specified::CounterDirectives> ConsumeCounterSet(TokenRange &tokens,
                                                             PropertyParserState &state) noexcept
  {
    // <'counter-set'> = [ <counter-name> <integer>? ]+ | none
    // https://drafts.csswg.org/css-lists/#propdef-counter-set

    return ConsumeCounter(tokens, state, 0);
  }

  bool ConsumeListStyleShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                                 ShorthandResult &result) noexcept
  {
    Maybe<Property> position;
    Maybe<Property> image;
    Maybe<Property> type;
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
      image = null;
      type = Property(PropertyId::ListStyleType, css::specified::ListStyleType {keywords::None {}});
    }
    else if (noneCount == 1uz)
    {
      // Use implicit none for list-style-image, but non-implicit for type.
      if (!type)
      {
        type = Property(PropertyId::ListStyleType, css::specified::ListStyleType {keywords::None {}});
      }
    }

    result.Add(PropertyId::ListStylePosition, krys::move(position));
    result.Add(PropertyId::ListStyleImage, krys::move(image));
    result.Add(PropertyId::ListStyleType, krys::move(type));

    return true;
  }

  Maybe<css::specified::ListStyleType> ConsumeListStyleType(TokenRange &tokens,
                                                            PropertyParserState &) noexcept
  {
    using css::specified::ListStyleType;
    if (ConsumeIdent<ValueId::None>(tokens))
    {
      return ListStyleType {keywords::None {}};
    }
    if (auto string = ConsumeString(tokens))
    {
      return ListStyleType {CSSOMStringAtom {*string}};
    }
    if (auto style = ConsumeCounterStyle(tokens))
    {
      return ListStyleType {krys::move(*style)};
    }
    return null;
  }
}

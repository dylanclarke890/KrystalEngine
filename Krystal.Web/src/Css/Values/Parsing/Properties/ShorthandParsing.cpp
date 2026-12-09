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

#include "Krystal.Web/Css/Values/Parsing/Properties/ShorthandParsing.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Cascade/PropertyInitialValues.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParser.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/ShorthandResult.hpp"

namespace krys::web::css::parse_property
{
  bool ConsumeStandardSpaceSeparatedShorthand(TokenRange &tokens, PropertyParserState &state,
                                              const PropertyShorthand &shorthand,
                                              ShorthandResult &result) noexcept
  {
    krys_debug_assert(state.CurrentProperty == shorthand.Id());
    krys_debug_assert(shorthand.Size() <= 6); // Existing shorthands have at most 6 longhands.

    Array<Maybe<Property>, 6> longhands;
    auto shorthandProperties = shorthand.Properties();

    do
    {
      bool foundLonghand = false;
      for (size_t i = 0uz; !foundLonghand && i < shorthand.Properties().size(); ++i)
      {
        if (longhands[i])
        {
          continue;
        }

        longhands[i] = PropertyParsing::ParseStylePropertyLonghand(tokens, shorthandProperties[i], state);

        if (longhands[i])
        {
          foundLonghand = true;
        }
      }

      if (!foundLonghand)
      {
        return false;
      }
    } while (!tokens.IsAtEnd());

    for (size_t i = 0uz; i < shorthand.Size(); ++i)
    {
      result.Add(shorthandProperties[i], krys::move(longhands[i]));
    }

    return true;
  }

  bool ConsumeCoalescingPairShorthand(TokenRange &tokens, PropertyParserState &state,
                                      const PropertyShorthand &shorthand, ShorthandResult &result) noexcept
  {
    krys_debug_assert(state.CurrentProperty == shorthand.Id());
    krys_debug_assert(shorthand.Size() == 2uz);

    auto longhands = shorthand.Properties();
    auto start = PropertyParsing::ParseStylePropertyLonghand(tokens, longhands[0], state);
    if (!start)
    {
      return false;
    }

    auto end = PropertyParsing::ParseStylePropertyLonghand(tokens, longhands[1], state);
    auto endImplicit = IsImplicit(!end);
    if (!end)
    {
      end = start;
    }

    result.Add(longhands[0], krys::move(start));
    result.Add(longhands[1], krys::move(end), endImplicit);

    return true;
  }

  bool ConsumeCoalescingQuadShorthand(TokenRange &tokens, PropertyParserState &state,
                                      const PropertyShorthand &shorthand, ShorthandResult &result) noexcept
  {
    krys_debug_assert(state.CurrentProperty == shorthand.Id());
    krys_debug_assert(shorthand.Size() == 4uz);

    auto longhands = shorthand.Properties();
    auto top = PropertyParsing::ParseStylePropertyLonghand(tokens, longhands[0], state);
    if (!top)
    {
      return false;
    }

    auto right = PropertyParsing::ParseStylePropertyLonghand(tokens, longhands[1], state);
    Maybe<Property> bottom;
    Maybe<Property> left;
    if (right)
    {
      bottom = PropertyParsing::ParseStylePropertyLonghand(tokens, longhands[2], state);
      if (bottom)
      {
        left = PropertyParsing::ParseStylePropertyLonghand(tokens, longhands[3], state);
      }
    }

    auto rightImplicit = IsImplicit(!right);
    auto bottomImplicit = IsImplicit(!bottom);
    auto leftImplicit = IsImplicit(!left);

    if (!right)
    {
      right = top;
    }

    if (!bottom)
    {
      bottom = top;
    }

    if (!left)
    {
      left = right;
    }

    result.Add(longhands[0], krys::move(top));
    result.Add(longhands[1], krys::move(right), rightImplicit);
    result.Add(longhands[2], krys::move(bottom), bottomImplicit);
    result.Add(longhands[3], krys::move(left), leftImplicit);

    return true;
  }

  Property CreateInitialItemProperty(PropertyId property) noexcept
  {
    // A value's references aren't counted atomically, so each thread has its own.
    thread_local HashMap<PropertyId, Property> initialProperties;
    if (auto it = initialProperties.find(property); it != initialProperties.end())
    {
      return it->second;
    }
    auto initialProperty = PropertyParser::ParseStylePropertyLonghand(
      property, CSSOMString {InitialValueTextForLonghand(property)}, UASheetParserContext());
    krys_assert(initialProperty && initialProperty->IsList() && initialProperty->ItemCount() == 1uz);
    return initialProperties.emplace(property, krys::move(*initialProperty)).first->second;
  }

  void AppendItems(Maybe<Property> &list, Property item) noexcept
  {
    if (list)
    {
      list->AppendItems(item);
    }
    else
    {
      list = krys::move(item);
    }
  }
}

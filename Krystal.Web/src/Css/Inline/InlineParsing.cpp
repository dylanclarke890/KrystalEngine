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

#include "Krystal.Web/Css/Inline/InlineParsing.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Inline/Specified/TextBoxEdge.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Syntax/ParserMode.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/ShorthandResult.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::parse_property
{
  bool ConsumeTextBoxShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                               ShorthandResult &result) noexcept
  {
    if (tokens.Peek().ValueId() == ValueId::Normal)
    {
      // if the single keyword normal is specified, it sets text-box-trim to none and text-box-edge to auto.
      result.Add(PropertyId::TextBoxTrim,
                 PropertyParsing::CreateKeywordProperty(PropertyId::TextBoxTrim, ValueId::None));
      result.Add(PropertyId::TextBoxEdge, css::specified::TextBoxEdge {keywords::Auto {}});

      DiscardIdent(tokens);
      return true;
    }

    Maybe<Property> textBoxTrim;
    Maybe<css::specified::TextBoxEdge> textBoxEdge;

    for (size_t propertiesParsed = 0uz; propertiesParsed < 2uz && !tokens.IsAtEnd(); ++propertiesParsed)
    {
      if (!textBoxTrim && (textBoxTrim = PropertyParsing::ConsumeTextBoxTrim(tokens)))
      {
        continue;
      }

      if (!textBoxEdge && (textBoxEdge = Parse<css::specified::TextBoxEdge>(tokens, state)))
      {
        continue;
      }

      // There has to be at least one valid longhand.
      return false;
    }

    // Omitting the text-box-edge value sets it to auto (the initial value)
    if (!textBoxEdge)
    {
      textBoxEdge = css::specified::TextBoxEdge {keywords::Auto {}};
    }

    // Omitting the text-box-trim value sets it to both (not the initial value)
    if (!textBoxTrim)
    {
      textBoxTrim = PropertyParsing::CreateKeywordProperty(PropertyId::TextBoxTrim, ValueId::TrimBoth);
    }

    result.Add(PropertyId::TextBoxTrim, krys::move(textBoxTrim));
    result.Add(PropertyId::TextBoxEdge, krys::move(textBoxEdge));

    return true;
  }
}

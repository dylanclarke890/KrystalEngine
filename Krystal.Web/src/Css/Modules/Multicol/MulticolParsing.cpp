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

#include "Krystal.Web/Css/Modules/Multicol/MulticolParsing.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserResult.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParserState.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"

namespace krys::web::css::parse_property
{
  bool ConsumeColumnsShorthand(TokenRange &tokens, PropertyParserState &state, const PropertyShorthand &,
                               PropertyParserResult &result) noexcept
  {
    RefPtr<Value> columnWidth;
    RefPtr<Value> columnCount;

    for (size_t propertiesParsed = 0uz; propertiesParsed < 2uz && !tokens.IsAtEnd(); ++propertiesParsed)
    {
      if (tokens.Peek().ValueId() == ValueId::Auto)
      {
        // 'auto' is a valid value for any of the two longhands, and at this point
        // we don't know which one(s) it is meant for. We need to see if there are other values first.
        DiscardIdent(tokens);
      }
      else
      {
        if (!columnWidth
            && (columnWidth =
                  PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::ColumnWidth, state)))
        {
          continue;
        }

        if (!columnCount
            && (columnCount =
                  PropertyParsing::ParseStylePropertyLonghand(tokens, PropertyId::ColumnCount, state)))
        {
          continue;
        }

        // If we didn't find at least one match, this is an invalid shorthand and we have to ignore it.
        return false;
      }
    }

    if (!tokens.IsAtEnd())
    {
      return false;
    }

    result.AddPropertyForCurrentShorthand(state, PropertyId::ColumnWidth, krys::move(columnWidth));
    result.AddPropertyForCurrentShorthand(state, PropertyId::ColumnCount, krys::move(columnCount));

    return true;
  }
}

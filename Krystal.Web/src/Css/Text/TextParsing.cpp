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

#include "Krystal.Web/Css/Text/TextParsing.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Properties/PropertyParsing.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/ShorthandResult.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::parse_property
{
  bool ConsumeTextWrapShorthand(TokenRange &tokens, PropertyParserState &, const PropertyShorthand &,
                                ShorthandResult &result) noexcept
  {
    Maybe<Property> mode;
    Maybe<Property> style;

    for (size_t propertiesParsed = 0uz; propertiesParsed < 2uz && !tokens.IsAtEnd(); ++propertiesParsed)
    {
      if (!mode && (mode = PropertyParsing::ConsumeTextWrapMode(tokens)))
      {
        continue;
      }

      if (!style && (style = PropertyParsing::ConsumeTextWrapStyle(tokens)))
      {
        continue;
      }

      // If we didn't find at least one match, this is an invalid shorthand and we have to ignore it.
      return false;
    }

    // Fill in default values if one was missing from the multi-value syntax.
    if (!mode)
    {
      mode = PropertyParsing::CreateKeywordProperty(PropertyId::TextWrapMode, KeywordId::Wrap);
    }

    if (!style)
    {
      style = PropertyParsing::CreateKeywordProperty(PropertyId::TextWrapStyle, KeywordId::Auto);
    }

    result.Add(PropertyId::TextWrapMode, krys::move(mode));
    result.Add(PropertyId::TextWrapStyle, krys::move(style));

    return true;
  }

  bool ConsumeWhiteSpaceShorthand(TokenRange &tokens, PropertyParserState &, const PropertyShorthand &,
                                  ShorthandResult &result) noexcept
  {
    Maybe<Property> whiteSpaceCollapse;
    Maybe<Property> textWrapMode;

    // Single value syntax.
    auto singleValueKeyword =
      ConsumeIdent<KeywordId::Normal, KeywordId::Pre, KeywordId::PreLine, KeywordId::PreWrap>(tokens);

    if (singleValueKeyword)
    {
      switch (*singleValueKeyword)
      {
        case KeywordId::Normal:
        {
          whiteSpaceCollapse =
            PropertyParsing::CreateKeywordProperty(PropertyId::WhiteSpaceCollapse, KeywordId::Collapse);
          textWrapMode = PropertyParsing::CreateKeywordProperty(PropertyId::TextWrapMode, KeywordId::Wrap);
          break;
        }
        case KeywordId::Pre:
        {
          whiteSpaceCollapse =
            PropertyParsing::CreateKeywordProperty(PropertyId::WhiteSpaceCollapse, KeywordId::Preserve);
          textWrapMode = PropertyParsing::CreateKeywordProperty(PropertyId::TextWrapMode, KeywordId::Nowrap);
          break;
        }
        case KeywordId::PreLine:
        {
          whiteSpaceCollapse =
            PropertyParsing::CreateKeywordProperty(PropertyId::WhiteSpaceCollapse, KeywordId::PreserveBreaks);
          textWrapMode = PropertyParsing::CreateKeywordProperty(PropertyId::TextWrapMode, KeywordId::Wrap);
          break;
        }
        case KeywordId::PreWrap:
        {
          whiteSpaceCollapse =
            PropertyParsing::CreateKeywordProperty(PropertyId::WhiteSpaceCollapse, KeywordId::Preserve);
          textWrapMode = PropertyParsing::CreateKeywordProperty(PropertyId::TextWrapMode, KeywordId::Wrap);
          break;
        }
        default:
        {
          krys_debug_assert(false);
          return false;
        }
      }
    }
    else
    {
      // Multi-value syntax.
      for (size_t propertiesParsed = 0uz; propertiesParsed < 2uz && !tokens.IsAtEnd(); ++propertiesParsed)
      {
        if (!whiteSpaceCollapse && (whiteSpaceCollapse = PropertyParsing::ConsumeWhiteSpaceCollapse(tokens)))
        {
          continue;
        }

        if (!textWrapMode && (textWrapMode = PropertyParsing::ConsumeTextWrapMode(tokens)))
        {
          continue;
        }

        // If we didn't find at least one match, this is an invalid shorthand and we have to ignore it.
        return false;
      }
    }

    // Fill in default values if one was missing from the multi-value syntax.
    if (!whiteSpaceCollapse)
    {
      whiteSpaceCollapse =
        PropertyParsing::CreateKeywordProperty(PropertyId::WhiteSpaceCollapse, KeywordId::Collapse);
    }

    if (!textWrapMode)
    {
      textWrapMode = PropertyParsing::CreateKeywordProperty(PropertyId::TextWrapMode, KeywordId::Wrap);
    }

    result.Add(PropertyId::WhiteSpaceCollapse, krys::move(whiteSpaceCollapse));
    result.Add(PropertyId::TextWrapMode, krys::move(textWrapMode));

    return true;
  }
}

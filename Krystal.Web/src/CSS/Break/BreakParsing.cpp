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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/CSS/Break/BreakParsing.hpp"
#include "Krystal.Web/CSS/Properties/PropertyParsing.hpp"
#include "Krystal.Web/CSS/Properties/ShorthandResult.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Parsing/Ident.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"

namespace krys::web::css::parse_property
{
  // FIXME: Support css-break-4's margin-break, `auto | keep | discard`.
  /// @see https://drafts.csswg.org/css-break-4/#propdef-margin-break

  namespace
  {
    KRYS_NODISCARD constexpr KeywordId MapFromPageBreakBetween(KeywordId value) noexcept
    {
      if (value == KeywordId::Always)
      {
        return KeywordId::Page;
      }

      if (value == KeywordId::Auto || value == KeywordId::Avoid || value == KeywordId::Left
          || value == KeywordId::Right)
      {
        return value;
      }

      return KeywordId::Invalid;
    }

    KRYS_NODISCARD constexpr KeywordId MapFromColumnRegionOrPageBreakInside(KeywordId value) noexcept
    {
      if (value == KeywordId::Auto || value == KeywordId::Avoid)
      {
        return value;
      }

      return KeywordId::Invalid;
    }
  }

  bool ConsumePageBreakAfterShorthand(TokenRange &tokens, PropertyParserState &, const PropertyShorthand &,
                                      ShorthandResult &result) noexcept
  {
    auto keyword = ConsumeIdent(tokens);
    if (!keyword)
    {
      return false;
    }

    auto value = MapFromPageBreakBetween(*keyword);
    if (value == KeywordId::Invalid)
    {
      return false;
    }

    result.Add(PropertyId::BreakAfter, PropertyParsing::CreateKeywordProperty(PropertyId::BreakAfter, value));

    return true;
  }

  bool ConsumePageBreakBeforeShorthand(TokenRange &tokens, PropertyParserState &, const PropertyShorthand &,
                                       ShorthandResult &result) noexcept
  {
    auto keyword = ConsumeIdent(tokens);
    if (!keyword)
    {
      return false;
    }

    auto value = MapFromPageBreakBetween(*keyword);
    if (value == KeywordId::Invalid)
    {
      return false;
    }

    result.Add(PropertyId::BreakBefore,
               PropertyParsing::CreateKeywordProperty(PropertyId::BreakBefore, value));

    return true;
  }

  bool ConsumePageBreakInsideShorthand(TokenRange &tokens, PropertyParserState &, const PropertyShorthand &,
                                       ShorthandResult &result) noexcept
  {
    auto keyword = ConsumeIdent(tokens);
    if (!keyword)
    {
      return false;
    }

    auto value = MapFromColumnRegionOrPageBreakInside(*keyword);
    if (value == KeywordId::Invalid)
    {
      return false;
    }

    result.Add(PropertyId::BreakInside,
               PropertyParsing::CreateKeywordProperty(PropertyId::BreakInside, value));

    return true;
  }
}

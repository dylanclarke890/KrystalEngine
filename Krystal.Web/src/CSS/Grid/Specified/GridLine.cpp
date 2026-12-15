/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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

#include "Krystal.Web/CSS/Grid/Specified/GridLine.hpp"
#include "Krystal.Text/Encodings/Decode.hpp"
#include "Krystal.Text/Encodings/Encode.hpp"
#include "Krystal.Text/Encodings/UTF.hpp"
#include "Krystal.Web/CSS/Grid/GridParsing.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Parsing/Ident.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css
{
  /// @brief @p value, or the empty value if there's none.
  template <typename T>
  KRYS_NODISCARD static Markable<T> MarkableGridLinePart(Maybe<T> value) noexcept
  {
    return value ? Markable<T> {krys::move(*value)} : Markable<T> {};
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::GridLine> Parse<specified::GridLine>::operator()(TokenRange &tokens,
                                                                    PropertyParserState &state,
                                                                    const NumberParsingOptions &) noexcept
  {
    using specified::GridLine;
    if (parse_property::ConsumeIdent<KeywordId::Auto>(tokens))
    {
      return GridLine {keywords::Auto {}};
    }

    auto copy = tokens;
    bool hasSpan = parse_property::ConsumeIdent<KeywordId::Span>(copy).has_value();
    auto number = css::Parse<specified::Integer<>>(copy, state);
    auto name = css::Parse<specified::GridLineName>(copy, state);
    if (!number && name)
    {
      number = css::Parse<specified::Integer<>>(copy, state);
    }
    if (!number && !name)
    {
      return null; // "span" alone is invalid too.
    }
    if (!hasSpan)
    {
      hasSpan = parse_property::ConsumeIdent<KeywordId::Span>(copy).has_value();
    }

    auto literal = number ? number->GetLiteral() : null;
    if (literal && (literal->Value == 0 || (hasSpan && literal->Value < 0)))
    {
      return null;
    }

    tokens = copy;
    if (hasSpan)
    {
      // A span of 1 line of a name is the name's default.
      if (name && literal && literal->Value == 1)
      {
        number = null;
      }
      return GridLine {specified::GridLineSpan {.Span = {},
                                                .Number = MarkableGridLinePart(krys::move(number)),
                                                .Name = MarkableGridLinePart(krys::move(name))}};
    }
    if (number)
    {
      return GridLine {specified::GridLineNumber {.Number = krys::move(*number),
                                                  .Name = MarkableGridLinePart(krys::move(name))}};
    }
    return GridLine {krys::move(*name)};
  }
}

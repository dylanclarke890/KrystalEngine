/*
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

#include "Krystal.Web/Css/Shapes/Specified/Types/PathFunction.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/CSSOM/Markup.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordVariant.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Svg/Internals/SVGPathByteStream.hpp"
#include "Krystal.Web/Svg/Internals/SVGPathUtilities.hpp"

namespace krys::web::css
{
  void SerialisePath(StringBuilder &builder, bool isEvenOdd, const SVGPathByteStream &data) noexcept
  {
    // @grammar <path()> = path( <'fill-rule'>? , <string> )

    if (isEvenOdd)
    {
      Serialise(builder, keywords::Evenodd {});
      builder.Append(u8", ");
    }

    // FIXME: Add version of `buildStringFromByteStream` that takes a `StringBuilder`.
    CSSOMString pathString;
    (void)svg::BuildStringFromByteStream(data, pathString, svg::PathParsingMode::UnalteredParsing);
    SerialiseString(pathString, builder);
  }
}

namespace krys::web::css::traits
{
  void Serialise<specified::Path>::operator()(StringBuilder &builder, const specified::Path &value) noexcept
  {
    SerialisePath(builder, value.FillRule && css::ToKeywordId(*value.FillRule) == KeywordId::Evenodd,
                  value.Data.ByteStream);
  }

  void CollectDependencies<specified::Path::PathData>::operator()(ComputedStyleDependencies &,
                                                                  const specified::Path::PathData &) noexcept
  {
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::Path> Parse<specified::Path>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                            const NumberParsingOptions &options) noexcept
  {
    auto copy = tokens;
    auto fillRule = css::Parse<specified::FillRule>(copy, state, options);
    if (fillRule && !parse_property::ConsumeComma(copy))
    {
      return null;
    }

    if (copy.Peek().Type() != TokenType::String)
    {
      return null;
    }
    SVGPathByteStream byteStream;
    if (!svg::BuildSVGPathByteStreamFromString(copy.ConsumeIncludingWhitespace().IdentCodePoints(),
                                               byteStream, svg::PathParsingMode::UnalteredParsing)
        || byteStream.IsEmpty())
    {
      return null;
    }

    tokens = copy;
    return specified::Path {.FillRule = krys::move(fillRule), .Data = {.ByteStream = krys::move(byteStream)}};
  }
}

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

#include "Krystal.Web/CSS/Masking/Specified/Clip.hpp"
#include "Krystal.Web/CSS/Borders/BordersParsing.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Parsing/Ident.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::Clip> Parse<specified::Clip>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                            const NumberParsingOptions &) noexcept
  {
    using specified::Clip;
    if (parse_property::ConsumeIdent<KeywordId::Auto>(tokens))
    {
      return Clip {keywords::Auto {}};
    }

    // @grammar rect() = rect( [ <length> | auto ]#{4} | [ <length> | auto ]{4} )
    // "<top>, <right>, <bottom>, and <left> may either have a <length> value or auto."
    // @see https://drafts.csswg.org/css-masking-1/#funcdef-clip-rect
    if (tokens.Peek().FunctionId() != KeywordId::Rect)
    {
      return null;
    }

    auto rangeCopy = tokens;
    TokenRange args = parse_property::ConsumeFunction(rangeCopy);

    auto consumeEdge = [&] -> Maybe<specified::ClipEdge>
    {
      if (parse_property::ConsumeIdent<KeywordId::Auto>(args))
      {
        return specified::ClipEdge {keywords::Auto {}};
      }
      if (auto length = css::Parse<specified::Length<>>(args, state))
      {
        return specified::ClipEdge {krys::move(*length)};
      }
      return null;
    };

    // Support both rect(t, r, b, l) and rect(t r b l).
    //
    // "User agents must support separation with commas, but may also support
    //  separation without commas (but not a combination), because a previous
    //  revision of this specification was ambiguous in this respect"
    auto top = consumeEdge();
    if (!top)
    {
      return null;
    }

    bool needsComma = parse_property::ConsumeComma(args);

    auto right = consumeEdge();
    if (!right || (needsComma && !parse_property::ConsumeComma(args)))
    {
      return null;
    }

    auto bottom = consumeEdge();
    if (!bottom || (needsComma && !parse_property::ConsumeComma(args)))
    {
      return null;
    }

    auto left = consumeEdge();
    if (!left || !args.IsAtEnd())
    {
      return null;
    }

    tokens = rangeCopy;
    return Clip {specified::ClipRect {CommaSeparated<RectEdges<specified::ClipEdge>> {
      krys::move(*top), krys::move(*right), krys::move(*bottom), krys::move(*left)}}};
  }
}

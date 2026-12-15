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

#include "Krystal.Web/Css/Inline/Specified/Types/TextEdge.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::TextEdge>
    Parse<specified::TextEdge>::operator()(TokenRange &tokens, PropertyParserState &state,
                                           const NumberParsingOptions &options) noexcept
  {
    auto over = css::Parse<specified::TextEdgeOver>(tokens, state, options);
    if (!over)
    {
      return null;
    }

    auto under = css::Parse<specified::TextEdgeUnder>(tokens, state, options);
    if (!under)
    {
      return specified::TextEdge {krys::move(*over), null};
    }

    // @see https://drafts.csswg.org/css-inline-3/#text-edges
    // "If only one value is specified, both edges are assigned that same keyword if possible; else text is
    // assumed as the missing value."
    auto overKeyword = krys::SwitchOn(*over, [](auto keyword) { return keyword.Value; });
    auto underKeyword = krys::SwitchOn(*under, [](auto keyword) { return keyword.Value; });
    auto implied =
      overKeyword == KeywordId::Cap || overKeyword == KeywordId::Ex ? KeywordId::Text : overKeyword;
    if (underKeyword == implied)
    {
      under = null;
    }
    return specified::TextEdge {krys::move(*over), krys::move(under)};
  }
}

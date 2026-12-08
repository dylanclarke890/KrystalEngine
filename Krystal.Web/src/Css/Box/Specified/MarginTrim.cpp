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

#include "Krystal.Web/Css/Box/Specified/MarginTrim.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::MarginTrim>
    Parse<specified::MarginTrim>::operator()(TokenRange &tokens, PropertyParserState &state,
                                             const NumberParsingOptions &options) noexcept
  {
    using specified::MarginTrim;

    if (parse_property::ConsumeIdent<ValueId::None>(tokens))
    {
      return MarginTrim {keywords::None {}};
    }

    if (auto axes = css::Parse<specified::MarginTrimAxes>(tokens, state, options))
    {
      return MarginTrim {krys::move(*axes)};
    }

    auto sides = css::Parse<specified::MarginTrimSides>(tokens, state, options);
    if (!sides)
    {
      return null;
    }

    // Both sides of an axis are the axis.
    const bool block = sides->BlockStart && sides->BlockEnd;
    const bool inlineAxis = sides->InlineStart && sides->InlineEnd;
    const bool anyBlock = sides->BlockStart || sides->BlockEnd;
    const bool anyInline = sides->InlineStart || sides->InlineEnd;
    if ((block || !anyBlock) && (inlineAxis || !anyInline))
    {
      specified::MarginTrimAxes axes;
      if (block)
      {
        axes.Block = keywords::Block {};
      }
      if (inlineAxis)
      {
        axes.Inline = keywords::Inline {};
      }
      return MarginTrim {krys::move(axes)};
    }

    return MarginTrim {krys::move(*sides)};
  }
}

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

#include "Krystal.Web/Css/Masking/Specified/ClipPath.hpp"
#include "Krystal.Web/Css/Borders/BordersParsing.hpp"
#include "Krystal.Web/Css/Shapes/ShapesParsing.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Parsing/Url.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::ClipPath> Parse<specified::ClipPath>::operator()(TokenRange &tokens,
                                                                    PropertyParserState &state,
                                                                    const NumberParsingOptions &) noexcept
  {
    if (parse_property::ConsumeIdent<ValueId::None>(tokens))
    {
      return specified::ClipPath {keywords::None {}};
    }

    if (auto url = parse_property::ConsumeUrl(tokens, state, {}))
    {
      return specified::ClipPath {krys::move(*url)};
    }

    Maybe<specified::BasicShape> shape;
    Maybe<specified::GeometryBox> box;
    while (!tokens.IsAtEnd())
    {
      if (!shape && (shape = parse_property::ConsumeBasicShape(tokens, state, {})))
      {
        continue;
      }
      if (!box && (box = css::Parse<specified::GeometryBox>(tokens, state)))
      {
        continue;
      }
      break;
    }
    if (!shape && !box)
    {
      return null;
    }

    // border-box is the default beside a shape.
    if (shape && box && HoldsAlternative<keywords::BorderBox>(*box))
    {
      box = null;
    }
    return specified::ClipPath {
      specified::ClipPath::ShapeAndBox {.Shape = krys::move(shape), .Box = krys::move(box)}};
  }
}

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

#include "Krystal.Web/CSS/Shapes/Specified/Types/EllipseFunction.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Parsing/Ident.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::Ellipse>
    Parse<specified::Ellipse>::operator()(TokenRange &tokens, PropertyParserState &state,
                                          const NumberParsingOptions &options) noexcept
  {
    using RadialSize = specified::Ellipse::RadialSize;

    auto copy = tokens;
    auto radii = css::Parse<SpaceSeparated<specified::Pair<RadialSize>>>(copy, state, options);
    Maybe<specified::Position> position;
    if (parse_property::ConsumeIdent<KeywordId::At>(copy))
    {
      position = css::Parse<specified::Position>(copy, state, options);
      if (!position)
      {
        return null;
      }
    }

    // FIXME: The spec says that `farthest-corner` should be the default, but this does not match the tests.
    if (!radii)
    {
      RadialSize closestSide {specified::Ellipse::Extent::ClosestSide};
      radii = SpaceSeparated<specified::Pair<RadialSize>> {closestSide, closestSide};
    }

    tokens = copy;
    return specified::Ellipse {.Radii = krys::move(*radii), .Position = krys::move(position)};
  }
}

/*
// Copyright (C) 2016-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Web/CSS/Transforms/Specified/Translate.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Syntax/TokenRange.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Parsing/Ident.hpp"
#include "Krystal.Web/CSS/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/CSS/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::traits
{
  Maybe<specified::Translate> Parse<specified::Translate>::operator()(TokenRange &tokens,
                                                                      PropertyParserState &state,
                                                                      const NumberParsingOptions &) noexcept
  {
    using specified::Translate;
    auto copy = tokens;
    auto create = [&](auto value) -> Maybe<Translate>
    {
      tokens = copy;
      return Translate {krys::move(value)};
    };
    if (parse_property::ConsumeIdent<KeywordId::None>(copy))
    {
      return create(keywords::None {});
    }

    // The translate property accepts 1-3 values, each specifying a translation against one axis, in the order
    // X, Y, then Z. If only one or two values are given, this specifies a 2d translation, equivalent to the
    // translate() function. If the second value is missing, it defaults to 0px. If three values are given,
    // this specifies a 3d translation, equivalent to the translate3d() function.

    using LengthPercentage = specified::LengthPercentage<>;
    auto x = css::Parse<LengthPercentage>(copy, state);
    if (!x)
    {
      return null;
    }
    if (copy.IsAtEnd())
    {
      return create(krys::move(*x));
    }

    auto y = css::Parse<LengthPercentage>(copy, state);
    if (!y)
    {
      return null;
    }
    // A zero z is left out, then a zero y, except for 0%, which the specification keeps.
    auto yLiteral = y->GetLiteral();
    bool yIsZero = yLiteral && yLiteral->Value == 0 && yLiteral->Unit != LengthPercentageUnit::Percentage;
    if (!copy.IsAtEnd())
    {
      auto z = css::Parse<specified::Length<>>(copy, state);
      if (!z)
      {
        return null;
      }
      if (!z->IsKnownZero())
      {
        return create(
          SpaceSeparated<AggregateTuple<LengthPercentage, LengthPercentage, specified::Length<>>> {
            krys::move(*x), krys::move(*y), krys::move(*z)});
      }
    }
    if (yIsZero)
    {
      return create(krys::move(*x));
    }
    return create(
      SpaceSeparated<AggregateTuple<LengthPercentage, LengthPercentage>> {krys::move(*x), krys::move(*y)});
  }
}

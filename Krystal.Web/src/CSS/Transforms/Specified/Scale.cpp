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

#include "Krystal.Web/CSS/Transforms/Specified/Scale.hpp"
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
  Maybe<specified::Scale> Parse<specified::Scale>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                              const NumberParsingOptions &) noexcept
  {
    using specified::Scale;
    using specified::ScaleFactor;
    auto copy = tokens;
    auto create = [&](auto value) -> Maybe<Scale>
    {
      tokens = copy;
      return Scale {krys::move(value)};
    };
    if (parse_property::ConsumeIdent<KeywordId::None>(copy))
    {
      return create(keywords::None {});
    }

    // The scale property accepts 1-3 values, each specifying a scale along one axis, in order X, Y, then Z.
    //
    // If only the X value is given, the Y value defaults to the same value.
    //
    // If one or two values are given, this specifies a 2d scaling, equivalent to the scale() function.
    // If three values are given, this specifies a 3d scaling, equivalent to the scale3d() function.

    auto x = css::Parse<ScaleFactor>(copy, state);
    if (!x)
    {
      return null;
    }
    if (copy.IsAtEnd())
    {
      return create(krys::move(*x));
    }

    auto y = css::Parse<ScaleFactor>(copy, state);
    if (!y)
    {
      return null;
    }
    auto knownNumber = [](const ScaleFactor &factor)
    {
      return krys::SwitchOn(
        factor,
        [](const specified::Number<> &number) -> Maybe<double>
        {
          auto literal = number.GetLiteral();
          return literal ? Maybe<double> {literal->Value} : null;
        },
        [](const specified::Percentage<> &) -> Maybe<double> { return null; });
    };
    if (!copy.IsAtEnd())
    {
      auto z = css::Parse<ScaleFactor>(copy, state);
      if (!z)
      {
        return null;
      }
      if (knownNumber(*z) != 1.0)
      {
        return create(SpaceSeparated<AggregateTuple<ScaleFactor, ScaleFactor, ScaleFactor>> {
          krys::move(*x), krys::move(*y), krys::move(*z)});
      }
    }
    if (auto known = knownNumber(*x); known && known == knownNumber(*y))
    {
      return create(krys::move(*x));
    }
    return create(SpaceSeparated<AggregateTuple<ScaleFactor, ScaleFactor>> {krys::move(*x), krys::move(*y)});
  }
}

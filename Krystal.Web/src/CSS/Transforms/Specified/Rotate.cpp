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

#include "Krystal.Web/CSS/Transforms/Specified/Rotate.hpp"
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
  Maybe<specified::Rotate> Parse<specified::Rotate>::operator()(TokenRange &tokens,
                                                                PropertyParserState &state,
                                                                const NumberParsingOptions &) noexcept
  {
    using specified::Rotate;
    auto copy = tokens;
    auto create = [&](auto value) -> Maybe<Rotate>
    {
      tokens = copy;
      return Rotate {krys::move(value)};
    };
    if (parse_property::ConsumeIdent<KeywordId::None>(copy))
    {
      return create(keywords::None {});
    }

    // The rotate property accepts an angle to rotate an element, and optionally an axis to rotate it around.
    //
    // If the axis is omitted, this specifies a 2d rotation, equivalent to the rotate() function.
    //
    // Otherwise, it specifies a 3d rotation: if x, y, or z is given, it specifies a rotation around that
    // axis, equivalent to the rotateX()/etc 3d transform functions. Alternately, the axis can be specified
    // explicitly by giving three numbers representing the x, y, and z components of an origin-centered
    // vector, equivalent to the rotate3d() function.

    using Number = specified::Number<>;
    using Angle = specified::Angle<>;
    Maybe<KeywordId> axis;
    SmallList<Number, 3> vector;
    auto consumeAxis = [&]
    {
      axis = parse_property::ConsumeIdent<KeywordId::X, KeywordId::Y, KeywordId::Z>(copy);
      if (axis)
      {
        return true;
      }
      while (vector.size() < 3uz)
      {
        auto number = css::Parse<Number>(copy, state);
        if (!number)
        {
          // None, or too few.
          return vector.empty();
        }
        vector.push_back(krys::move(*number));
      }
      return true;
    };

    if (!consumeAxis())
    {
      return null;
    }
    auto angle = css::Parse<Angle>(copy, state);
    if (!angle)
    {
      return null;
    }
    if (!axis && vector.empty() && !copy.IsAtEnd() && !consumeAxis())
    {
      return null;
    }

    // An axis vector along one axis is the same as its keyword, and one along z is the same as no axis.
    if (!vector.empty())
    {
      auto isAlong = [&](size_t index)
      {
        for (size_t i = 0uz; i < 3uz; ++i)
        {
          if (i == index ? !vector[i].IsKnownNotZero() : !vector[i].IsKnownZero())
          {
            return false;
          }
        }
        return true;
      };
      if (isAlong(0uz))
      {
        axis = KeywordId::X;
      }
      else if (isAlong(1uz))
      {
        axis = KeywordId::Y;
      }
      else if (!isAlong(2uz))
      {
        return create(SpaceSeparated<AggregateTuple<Number, Number, Number, Angle>> {
          krys::move(vector[0]), krys::move(vector[1]), krys::move(vector[2]), krys::move(*angle)});
      }
    }
    if (axis == KeywordId::X)
    {
      return create(SpaceSeparated<AggregateTuple<keywords::X, Angle>> {keywords::X {}, krys::move(*angle)});
    }
    if (axis == KeywordId::Y)
    {
      return create(SpaceSeparated<AggregateTuple<keywords::Y, Angle>> {keywords::Y {}, krys::move(*angle)});
    }
    return create(krys::move(*angle));
  }
}

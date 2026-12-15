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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Images/Generic/RadialExtent.hpp"
#include "Krystal.Web/CSS/Shapes/ShapeSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Specified/Position.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"
#include "Krystal.Web/CSS/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  /// @grammar <circle()> = circle( <radial-size>? [ at <position> ]? )
  /// @see https://drafts.csswg.org/css-shapes-1/#funcdef-basic-shape-circle
  struct Circle
  {
    using Extent = RadialExtent;
    // FIXME: The spec says that this should take Length, not a LengthPercentage, but this does not match
    // the tests.
    using Length = specified::LengthPercentage<NonNegative>;
    using RadialSize = Variant<Length, Extent>;

    RadialSize Radius;
    Maybe<specified::Position> Position;

    KRYS_NODISCARD bool operator==(const Circle &) const noexcept = default;
  };

  struct CircleFunction : Function<keywords::Circle, Circle>
  {
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::Circle>
  {
    KRYS_NODISCARD Maybe<specified::Circle> operator()(TokenRange &, PropertyParserState &,
                                                       const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Shape<specified::Circle> : TupleShape<&specified::Circle::Radius, &specified::Circle::Position>
  {
  };
}

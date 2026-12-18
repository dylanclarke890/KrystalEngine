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

#include "Krystal.Web/CSS/Shapes/Computed/Types/RectFunction.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageReflection.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"

namespace krys::web::css
{
  computed::Inset ToComputedInset(const specified::RectShape &value,
                                  const ComputationContext &context) noexcept
  {
    // "An auto value makes the edge of the box coincide with the corresponding edge of the
    //  reference box: it’s equivalent to 0% as the first (top) or fourth (left) value, and
    //  equivalent to 100% as the second (right) or third (bottom) value."
    // @see https://drafts.csswg.org/css-shapes-1/#funcdef-basic-shape-rect

    // Conversion applies reflection to the trailing (right/bottom) edges to convert from rect()
    // form to inset() form. This means that all the `auto` values are converted to 0%.

    auto convertLeadingEdge =
      [&](const Variant<specified::LengthPercentage<>, keywords::Auto> &edge) -> computed::LengthPercentage<>
    {
      return krys::SwitchOn(
        edge, [&](const specified::LengthPercentage<> &value) -> computed::LengthPercentage<>
        { return ToComputed(value, context); },
        [&](const keywords::Auto &) -> computed::LengthPercentage<> { return 0_css_percentage; });
    };

    auto convertTrailingEdge =
      [&](const Variant<specified::LengthPercentage<>, keywords::Auto> &edge) -> computed::LengthPercentage<>
    {
      return krys::SwitchOn(
        edge, [&](const specified::LengthPercentage<> &value) -> computed::LengthPercentage<>
        { return css::Reflect(ToComputed(value, context)); },
        [&](const keywords::Auto &) -> computed::LengthPercentage<> { return 0_css_percentage; });
    };

    return {.Insets =
              {
                convertLeadingEdge(value.Edges->Top()),
                convertTrailingEdge(value.Edges->Right()),
                convertTrailingEdge(value.Edges->Bottom()),
                convertLeadingEdge(value.Edges->Left()),
              },
            .Radii = ToComputed<computed::BorderRadius>(value.Radii, context)};
  }
}

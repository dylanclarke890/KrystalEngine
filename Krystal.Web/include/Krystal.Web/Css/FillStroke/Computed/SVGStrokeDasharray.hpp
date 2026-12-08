/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Core/Containers/FixedList.hpp"
#include "Krystal.Web/Css/FillStroke/Specified/StrokeLength.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthPercentage.hpp"
#include "Krystal.Web/Css/Values/Generic/ListOrNone.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"

namespace krys::web::css::computed
{
  // <dasharray-value> = [ <length-percentage [0,∞]> | <number [0,∞]>@(converted-to-px) ]
  using SVGStrokeDasharrayValueLength = css::computed::LengthPercentage<css::NonNegative>;

  struct SVGStrokeDasharrayValue
  {
    using Fixed = SVGStrokeDasharrayValueLength::Fixed;
    using Percentage = SVGStrokeDasharrayValueLength::Percentage;
    using Calc = SVGStrokeDasharrayValueLength::Calc;

    SVGStrokeDasharrayValueLength Value;

    SVGStrokeDasharrayValue(SVGStrokeDasharrayValueLength &&length) noexcept : Value {krys::move(length)}
    {
    }

    SVGStrokeDasharrayValue(css::UnitConstant<css::LengthUnit::Px> constant) noexcept : Value {constant}
    {
    }

    SVGStrokeDasharrayValue(css::UnitConstant<css::PercentageUnit::Percentage> constant) noexcept
        : Value {constant}
    {
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(Value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD bool operator==(const SVGStrokeDasharrayValue &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(SVGStrokeDasharrayValue, Value);

  // <dasharray> = [ <dasharray-value>+ ]#
  using SVGStrokeDasharrayList = css::CommaSeparated<FixedList<SVGStrokeDasharrayValue>>;

  // <'stroke-dasharray'> = none | <dasharray>
  // NOTE: Unitless numbers come from SVG 2's definition; fill-stroke-3 takes only <length-percentage>.
  // https://drafts.csswg.org/fill-stroke-3/#propdef-stroke-dasharray
  struct SVGStrokeDasharray : css::ListOrNone<SVGStrokeDasharrayList>
  {
    using css::ListOrNone<SVGStrokeDasharrayList>::ListOrNone;
  };
}

namespace krys::web::css
{
  template <>
  struct traits::ToComputed<computed::SVGStrokeDasharray>
  {
    KRYS_NODISCARD computed::SVGStrokeDasharray operator()(const specified::StrokeDasharray &,
                                                           const style::BuilderState &) noexcept;
  };

  template <>
  struct traits::Blend<computed::SVGStrokeDasharray>
  {
    KRYS_NODISCARD computed::SVGStrokeDasharray operator()(const computed::SVGStrokeDasharray &,
                                                           const computed::SVGStrokeDasharray &,
                                                           const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::SVGStrokeDasharrayValue)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::SVGStrokeDasharray)

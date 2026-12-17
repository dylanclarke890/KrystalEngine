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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/FillStroke/Specified/StrokeDashoffset.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentage.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConstant.hpp"

namespace krys::web::css::computed
{
  using StrokeDashoffsetLength = computed::LengthPercentage<>;

  // NOTE: Unitless numbers come from SVG 2's definition; fill-stroke-3 takes only <length-percentage>.
  /// @see https://drafts.csswg.org/fill-stroke-3/#propdef-stroke-dashoffset
  struct StrokeDashoffset
  {
    using Fixed = StrokeDashoffsetLength::Fixed;
    using Percentage = StrokeDashoffsetLength::Percentage;
    using Calc = StrokeDashoffsetLength::Calc;

    StrokeDashoffsetLength Value;

    StrokeDashoffset(StrokeDashoffsetLength &&length) noexcept : Value {krys::move(length)}
    {
    }

    StrokeDashoffset(UnitConstant<NumberUnit::Number> constant) noexcept
        : Value {Fixed {static_cast<float>(constant.Value)}}
    {
    }

    StrokeDashoffset(UnitConstant<LengthUnit::Px> constant) noexcept : Value {constant}
    {
    }

    StrokeDashoffset(UnitConstant<PercentageUnit::Percentage> constant) noexcept : Value {constant}
    {
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(Value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD bool operator==(const StrokeDashoffset &) const noexcept = default;
  };

  KRYS_NODISCARD inline StrokeDashoffset InitialStrokeDashOffset() noexcept
  {
    using namespace css::literals;
    return 0_css_number;
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::StrokeDashoffset>
  {
    KRYS_NODISCARD computed::StrokeDashoffset operator()(const specified::StrokeDashoffset &,
                                                         const ComputationContext &) noexcept;
  };

  template <>
  struct Shape<computed::StrokeDashoffset> : TupleShape<&computed::StrokeDashoffset::Value>
  {
  };
}

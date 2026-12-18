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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/FillStroke/Specified/StrokeWidth.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentage.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConstant.hpp"

namespace krys::web::css::computed
{
  using StrokeWidthLength = computed::LengthPercentage<NonNegative>;

  // FIXME: The current spec has the grammar as <'stroke-width'> = <length-percentage [0,∞]>#.
  /// @see https://drafts.csswg.org/fill-stroke-3/#propdef-stroke-width
  struct StrokeWidth
  {
    using Fixed = StrokeWidthLength::Fixed;
    using Percentage = StrokeWidthLength::Percentage;
    using Calc = StrokeWidthLength::Calc;

    StrokeWidthLength Value;

    StrokeWidth(StrokeWidthLength &&length) noexcept : Value {krys::move(length)}
    {
    }

    StrokeWidth(UnitConstant<LengthUnit::Px> constant) noexcept : Value {constant}
    {
    }

    StrokeWidth(UnitConstant<PercentageUnit::Percentage> constant) noexcept : Value {constant}
    {
    }

    KRYS_NODISCARD bool IsPossiblyPositive() const noexcept
    {
      return Value.IsPossiblyPositive();
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(Value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD bool operator==(const StrokeWidth &) const noexcept = default;
  };

  KRYS_NODISCARD inline StrokeWidth InitialStrokeWidth() noexcept
  {
    using namespace css::literals;
    return 1_css_px;
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::StrokeWidth>
  {
    KRYS_NODISCARD computed::StrokeWidth operator()(const specified::StrokeWidth &,
                                                    const ComputationContext &) noexcept;
  };

  template <>
  struct Shape<computed::StrokeWidth> : TupleShape<&computed::StrokeWidth::Value>
  {
  };
}

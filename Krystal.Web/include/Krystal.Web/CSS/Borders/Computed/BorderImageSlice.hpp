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
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConstant.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::specified
{
  struct BorderImageSlice;
}

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-borders-4/#propdef-border-image-slice
  struct BorderImageSliceValue
  {
    using Number = computed::Number<NonNegative, float>;
    using Percentage = computed::Percentage<NonNegative, float>;

    constexpr BorderImageSliceValue(Number number) noexcept : _value {number}
    {
    }

    constexpr BorderImageSliceValue(UnitConstant<NumberUnit::Number> constant) noexcept
        : _value {Number {constant}}
    {
    }

    constexpr BorderImageSliceValue(Percentage percentage) noexcept : _value {percentage}
    {
    }

    constexpr BorderImageSliceValue(UnitConstant<PercentageUnit::Percentage> constant) noexcept
        : _value {Percentage {constant}}
    {
    }

    KRYS_NODISCARD constexpr bool IsNumber() const noexcept
    {
      return krys::HoldsAlternative<Number>(_value);
    }

    KRYS_NODISCARD constexpr bool IsPercentage() const noexcept
    {
      return krys::HoldsAlternative<Percentage>(_value);
    }

    template <typename... F>
    constexpr decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(_value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD constexpr bool operator==(const BorderImageSliceValue &) const noexcept = default;

    KRYS_NODISCARD constexpr bool HasSameType(const BorderImageSliceValue &other) const noexcept
    {
      return _value.index() == other._value.index();
    }

  private:
    friend struct traits::Blend<BorderImageSliceValue>;

    Variant<Number, Percentage> _value {Percentage {100}};
  };

  /// @see https://drafts.csswg.org/css-backgrounds/#propdef-border-image-slice
  struct BorderImageSlice
  {
    using Value = BorderImageSliceValue;
    using Edges = SpaceSeparated<Coalescing<RectEdges<Value>>>;

    Edges Values {Value::Percentage {100}};
    Maybe<keywords::Fill> Fill;

    BorderImageSlice(Edges values, Maybe<keywords::Fill> fill = {}) noexcept
        : Values {krys::move(values)}, Fill {fill}
    {
    }

    BorderImageSlice(Value top, Value right, Value bottom, Value left,
                     Maybe<keywords::Fill> fill = {}) noexcept
        : Values {top, right, bottom, left}, Fill {fill}
    {
    }

    BorderImageSlice(Value value, Maybe<keywords::Fill> fill = {}) noexcept : Values {value}, Fill {fill}
    {
    }

    BorderImageSlice(Value::Number number, Maybe<keywords::Fill> fill = {}) noexcept
        : Values {number}, Fill {fill}
    {
    }

    BorderImageSlice(UnitConstant<NumberUnit::Number> constant, Maybe<keywords::Fill> fill = {}) noexcept
        : Values {Value::Number {constant}}, Fill {fill}
    {
    }

    BorderImageSlice(Value::Percentage percentage, Maybe<keywords::Fill> fill = {}) noexcept
        : Values {percentage}, Fill {fill}
    {
    }

    BorderImageSlice(UnitConstant<PercentageUnit::Percentage> constant,
                     Maybe<keywords::Fill> fill = {}) noexcept
        : Values {Value::Percentage {constant}}, Fill {fill}
    {
    }

    KRYS_NODISCARD bool operator==(const BorderImageSlice &) const noexcept = default;
  };

  KRYS_NODISCARD inline BorderImageSlice InitialBorderImageSlice() noexcept
  {
    using namespace css::literals;
    return 100_css_percentage;
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::BorderImageSlice> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct ToComputed<computed::BorderImageSlice>
  {
    KRYS_NODISCARD computed::BorderImageSlice operator()(const specified::BorderImageSlice &,
                                                         const ComputationContext &) noexcept;
  };

  template <>
  struct Blend<computed::BorderImageSliceValue>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::BorderImageSliceValue &,
                                        const computed::BorderImageSliceValue &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::BorderImageSliceValue &,
                                                    const computed::BorderImageSliceValue &) noexcept;

    KRYS_NODISCARD computed::BorderImageSliceValue operator()(const computed::BorderImageSliceValue &,
                                                              const computed::BorderImageSliceValue &,
                                                              const BlendingContext &) noexcept;
  };

  template <>
  struct Blend<computed::BorderImageSlice>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::BorderImageSlice &,
                                        const computed::BorderImageSlice &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::BorderImageSlice &,
                                                    const computed::BorderImageSlice &) noexcept;

    KRYS_NODISCARD computed::BorderImageSlice operator()(const computed::BorderImageSlice &,
                                                         const computed::BorderImageSlice &,
                                                         const BlendingContext &) noexcept;
  };

  template <>
  struct Shape<computed::BorderImageSlice>
      : TupleShape<&computed::BorderImageSlice::Values, &computed::BorderImageSlice::Fill>
  {
  };

  template <>
  struct Shape<computed::BorderImageSliceValue> : VariantShape
  {
  };
}

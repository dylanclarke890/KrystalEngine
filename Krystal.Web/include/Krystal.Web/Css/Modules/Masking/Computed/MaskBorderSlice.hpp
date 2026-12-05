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

#include "Krystal.Web/Css/Modules/Values/Computed/PrimitiveNumeric.hpp"

namespace krys::web::css::computed
{
  // <mask-border-slice-value> = <number [0,∞]> | <percentage [0,∞]>
  struct MaskBorderSliceValue
  {
    using Number = css::computed::Number<css::NonNegative, float>;
    using Percentage = css::computed::Percentage<css::NonNegative, float>;

    constexpr MaskBorderSliceValue(Number number) noexcept : _value {number}
    {
    }

    constexpr MaskBorderSliceValue(css::ValueLiteral<css::NumberUnit::Number> literal) noexcept
        : _value {Number {literal}}
    {
    }

    constexpr MaskBorderSliceValue(Percentage percentage) noexcept : _value {percentage}
    {
    }

    constexpr MaskBorderSliceValue(css::ValueLiteral<css::PercentageUnit::Percentage> literal) noexcept
        : _value {Percentage {literal}}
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

    KRYS_NODISCARD constexpr bool operator==(const MaskBorderSliceValue &) const noexcept = default;

    KRYS_NODISCARD constexpr bool HasSameType(const MaskBorderSliceValue &other) const noexcept
    {
      return _value.index() == other._value.index();
    }

  private:
    friend struct style::Blending<MaskBorderSliceValue>;

    Variant<Number, Percentage> _value {Number {0}};
  };

  // <'mask-border-slice'> = [<number [0,∞]> | <percentage [0,∞]>]{1,4} && fill?
  // https://drafts.csswg.org/css-masking-1/#propdef-mask-border-slice
  struct MaskBorderSlice
  {
    using Value = MaskBorderSliceValue;
    using Edges = css::MinimallySerialisingSpaceSeparatedRectEdges<Value>;

    Edges Values {Value::Number {0}};
    Maybe<css::keywords::Fill> Fill;

    MaskBorderSlice(Edges values, Maybe<css::keywords::Fill> fill = {}) noexcept
        : Values {krys::move(values)}, Fill {fill}
    {
    }

    MaskBorderSlice(Value top, Value right, Value bottom, Value left,
                    Maybe<css::keywords::Fill> fill = {}) noexcept
        : Values {top, right, bottom, left}, Fill {fill}
    {
    }

    MaskBorderSlice(Value value, Maybe<css::keywords::Fill> fill = {}) noexcept : Values {value}, Fill {fill}
    {
    }

    MaskBorderSlice(Value::Number number, Maybe<css::keywords::Fill> fill = {}) noexcept
        : Values {number}, Fill {fill}
    {
    }

    MaskBorderSlice(css::ValueLiteral<css::NumberUnit::Number> literal,
                    Maybe<css::keywords::Fill> fill = {}) noexcept
        : Values {Value::Number {literal}}, Fill {fill}
    {
    }

    MaskBorderSlice(Value::Percentage percentage, Maybe<css::keywords::Fill> fill = {}) noexcept
        : Values {percentage}, Fill {fill}
    {
    }

    MaskBorderSlice(css::ValueLiteral<css::PercentageUnit::Percentage> literal,
                    Maybe<css::keywords::Fill> fill = {}) noexcept
        : Values {Value::Percentage {literal}}, Fill {fill}
    {
    }

    KRYS_NODISCARD bool operator==(const MaskBorderSlice &) const noexcept = default;
  };

  template <size_t I>
  const auto &get(const MaskBorderSlice &value)
  {
    if constexpr (!I)
    {
      return value.Values;
    }
    else if constexpr (I == 1)
    {
      return value.Fill;
    }
  }
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::MaskBorderSlice>
  {
    KRYS_NODISCARD css::computed::MaskBorderSlice operator()(BuilderState &, const css::Value &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::MaskBorderSlice>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::MaskBorderSlice &) noexcept;
  };

  // MARK: - Blending

  template <>
  struct Blending<css::computed::MaskBorderSliceValue>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::MaskBorderSliceValue &,
                                        const css::computed::MaskBorderSliceValue &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const css::computed::MaskBorderSliceValue &,
                                                    const css::computed::MaskBorderSliceValue &) noexcept;

    KRYS_NODISCARD static css::computed::MaskBorderSliceValue
      Blend(const css::computed::MaskBorderSliceValue &, const css::computed::MaskBorderSliceValue &,
            const BlendingContext &) noexcept;
  };

  template <>
  struct Blending<css::computed::MaskBorderSlice>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::MaskBorderSlice &,
                                        const css::computed::MaskBorderSlice &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const css::computed::MaskBorderSlice &,
                                                    const css::computed::MaskBorderSlice &) noexcept;

    KRYS_NODISCARD static css::computed::MaskBorderSlice Blend(const css::computed::MaskBorderSlice &,
                                                               const css::computed::MaskBorderSlice &,
                                                               const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::MaskBorderSlice, 2)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::MaskBorderSliceValue)

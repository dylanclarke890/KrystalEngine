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
#include "Krystal.Web/CSS/Values/Units/UnitConstant.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::specified
{
  struct BorderImageOutset;
}

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-borders-4/#propdef-border-image-outset
  struct BorderImageOutsetValue
  {
    using Length = computed::Length<NonNegative, float>;
    using Number = computed::Number<NonNegative, float>;

    constexpr BorderImageOutsetValue(Length length) noexcept : _value {length}
    {
    }

    constexpr BorderImageOutsetValue(UnitConstant<LengthUnit::Px> constant) noexcept
        : _value {Length {constant}}
    {
    }

    constexpr BorderImageOutsetValue(Number number) noexcept : _value {number}
    {
    }

    constexpr BorderImageOutsetValue(UnitConstant<NumberUnit::Number> constant) noexcept
        : _value {Number {constant}}
    {
    }

    KRYS_NODISCARD constexpr bool IsLength() const noexcept
    {
      return krys::HoldsAlternative<Length>(_value);
    }

    KRYS_NODISCARD constexpr bool IsNumber() const noexcept
    {
      return krys::HoldsAlternative<Number>(_value);
    }

    template <typename... F>
    constexpr decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(_value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD constexpr bool IsZero() const noexcept
    {
      return SwitchOn([&](auto &value) { return value == 0; });
    }

    KRYS_NODISCARD constexpr bool operator==(const BorderImageOutsetValue &) const noexcept = default;

    KRYS_NODISCARD constexpr bool HasSameType(const BorderImageOutsetValue &other) const noexcept
    {
      return _value.index() == other._value.index();
    }

  private:
    friend struct traits::Blend<BorderImageOutsetValue>;

    Variant<Length, Number> _value {Number {0}};
  };

  /// @see https://drafts.csswg.org/css-backgrounds/#propdef-border-image-outset
  struct BorderImageOutset
  {
    using Value = BorderImageOutsetValue;
    using Edges = SpaceSeparated<Coalescing<RectEdges<Value>>>;

    Edges Values {Value {Value::Number {0}}};

    BorderImageOutset(Edges values) noexcept : Values {krys::move(values)}
    {
    }

    BorderImageOutset(Value top, Value right, Value bottom, Value left) noexcept
        : Values {top, right, bottom, left}
    {
    }

    BorderImageOutset(Value value) noexcept : Values {krys::move(value)}
    {
    }

    BorderImageOutset(Value::Length length) noexcept : Values {length}
    {
    }

    BorderImageOutset(UnitConstant<LengthUnit::Px> constant) noexcept : Values {Value::Length {constant}}
    {
    }

    BorderImageOutset(Value::Number number) noexcept : Values {number}
    {
    }

    BorderImageOutset(UnitConstant<NumberUnit::Number> constant) noexcept : Values {Value::Number {constant}}
    {
    }

    KRYS_NODISCARD bool IsZero() const noexcept
    {
      return Values->AllOf([](auto &edge) { return edge.IsZero(); });
    }

    KRYS_NODISCARD bool operator==(const BorderImageOutset &) const noexcept = default;
  };

  KRYS_NODISCARD inline BorderImageOutset InitialBorderImageOutset() noexcept
  {
    using namespace css::literals;
    return 0_css_number;
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::BorderImageOutset>
  {
    KRYS_NODISCARD computed::BorderImageOutset operator()(const specified::BorderImageOutset &,
                                                          const ComputationContext &) noexcept;
  };

  template <>
  struct Blend<computed::BorderImageOutsetValue>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::BorderImageOutsetValue &,
                                        const computed::BorderImageOutsetValue &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::BorderImageOutsetValue &,
                                                    const computed::BorderImageOutsetValue &) noexcept;

    KRYS_NODISCARD computed::BorderImageOutsetValue operator()(const computed::BorderImageOutsetValue &,
                                                               const computed::BorderImageOutsetValue &,
                                                               const BlendingContext &) noexcept;
  };

  template <>
  struct Blend<computed::BorderImageOutset>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::BorderImageOutset &,
                                        const computed::BorderImageOutset &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::BorderImageOutset &,
                                                    const computed::BorderImageOutset &) noexcept;

    KRYS_NODISCARD computed::BorderImageOutset operator()(const computed::BorderImageOutset &,
                                                          const computed::BorderImageOutset &,
                                                          const BlendingContext &) noexcept;
  };

  template <>
  struct Shape<computed::BorderImageOutset> : TupleShape<&computed::BorderImageOutset::Values>
  {
  };

  template <>
  struct Shape<computed::BorderImageOutsetValue> : VariantShape
  {
  };
}

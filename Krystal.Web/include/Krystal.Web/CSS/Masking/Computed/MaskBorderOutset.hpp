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
  struct MaskBorderOutsetValue
  {
    using Length = computed::Length<NonNegative, float>;
    using Number = computed::Number<NonNegative, float>;

    constexpr MaskBorderOutsetValue(Length length) noexcept : _value {length}
    {
    }

    constexpr MaskBorderOutsetValue(UnitConstant<LengthUnit::Px> constant) noexcept
        : _value {Length {constant}}
    {
    }

    constexpr MaskBorderOutsetValue(Number number) noexcept : _value {number}
    {
    }

    constexpr MaskBorderOutsetValue(UnitConstant<NumberUnit::Number> constant) noexcept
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

    KRYS_NODISCARD constexpr bool operator==(const MaskBorderOutsetValue &) const noexcept = default;

    KRYS_NODISCARD constexpr bool HasSameType(const MaskBorderOutsetValue &other) const noexcept
    {
      return _value.index() == other._value.index();
    }

  private:
    friend struct traits::Blend<MaskBorderOutsetValue>;

    Variant<Length, Number> _value {Number {0}};
  };

  /// @see https://drafts.csswg.org/css-masking-1/#propdef-mask-border-outset
  struct MaskBorderOutset
  {
    using Value = MaskBorderOutsetValue;
    using Edges = SpaceSeparated<Coalescing<RectEdges<Value>>>;

    Edges Values {Value {Value::Number {0}}};

    MaskBorderOutset(Edges values) noexcept : Values {krys::move(values)}
    {
    }

    MaskBorderOutset(Value top, Value right, Value bottom, Value left) noexcept
        : Values {top, right, bottom, left}
    {
    }

    MaskBorderOutset(Value value) noexcept : Values {krys::move(value)}
    {
    }

    MaskBorderOutset(Value::Length length) noexcept : Values {length}
    {
    }

    MaskBorderOutset(UnitConstant<LengthUnit::Px> constant) noexcept : Values {Value::Length {constant}}
    {
    }

    MaskBorderOutset(Value::Number number) noexcept : Values {number}
    {
    }

    MaskBorderOutset(UnitConstant<NumberUnit::Number> constant) noexcept : Values {Value::Number {constant}}
    {
    }

    KRYS_NODISCARD bool IsZero() const noexcept
    {
      return Values->AllOf([](auto &edge) { return edge.IsZero(); });
    }

    KRYS_NODISCARD bool operator==(const MaskBorderOutset &) const noexcept = default;
  };

  KRYS_NODISCARD inline MaskBorderOutset InitialMaskBorderOutset() noexcept
  {
    using namespace css::literals;
    return 0_css_number;
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::MaskBorderOutset>
  {
    KRYS_NODISCARD computed::MaskBorderOutset operator()(const specified::BorderImageOutset &,
                                                         const ComputationContext &) noexcept;
  };

  template <>
  struct Blend<computed::MaskBorderOutsetValue>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::MaskBorderOutsetValue &,
                                        const computed::MaskBorderOutsetValue &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::MaskBorderOutsetValue &,
                                                    const computed::MaskBorderOutsetValue &) noexcept;

    KRYS_NODISCARD computed::MaskBorderOutsetValue operator()(const computed::MaskBorderOutsetValue &,
                                                              const computed::MaskBorderOutsetValue &,
                                                              const BlendingContext &) noexcept;
  };

  template <>
  struct Blend<computed::MaskBorderOutset>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::MaskBorderOutset &,
                                        const computed::MaskBorderOutset &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::MaskBorderOutset &,
                                                    const computed::MaskBorderOutset &) noexcept;

    KRYS_NODISCARD computed::MaskBorderOutset operator()(const computed::MaskBorderOutset &,
                                                         const computed::MaskBorderOutset &,
                                                         const BlendingContext &) noexcept;
  };

  template <>
  struct Shape<computed::MaskBorderOutset> : TupleShape<&computed::MaskBorderOutset::Values>
  {
  };

  template <>
  struct Shape<computed::MaskBorderOutsetValue> : VariantShape
  {
  };
}

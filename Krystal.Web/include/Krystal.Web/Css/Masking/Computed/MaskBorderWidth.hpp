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

#include "Krystal.Web/Css/Values/Computed/LengthPercentage.hpp"
#include "Krystal.Web/Css/Values/Generic/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::specified
{
  struct BorderImageWidth;
}

namespace krys::web::css::computed
{
  using MaskBorderWidthValueLength = css::computed::LengthPercentage<css::NonNegative>;

  // <mask-border-width-value> = <length-percentage [0,∞]> | <number [0,∞]> | auto
  struct MaskBorderWidthValue
  {
    using LengthPercentage = MaskBorderWidthValueLength;
    using Number = css::computed::Number<css::NonNegative, float>;

    MaskBorderWidthValue(css::keywords::Auto keyword) noexcept : _value {keyword}
    {
    }

    MaskBorderWidthValue(LengthPercentage &&length) noexcept : _value {krys::move(length)}
    {
    }

    MaskBorderWidthValue(css::UnitConstant<css::LengthUnit::Px> constant) noexcept
        : _value {LengthPercentage {constant}}
    {
    }

    MaskBorderWidthValue(css::UnitConstant<css::PercentageUnit::Percentage> constant) noexcept
        : _value {LengthPercentage {constant}}
    {
    }

    MaskBorderWidthValue(Number number) noexcept : _value {number}
    {
    }

    MaskBorderWidthValue(css::UnitConstant<css::NumberUnit::Number> constant) noexcept
        : _value {Number {constant}}
    {
    }

    KRYS_NODISCARD bool IsAuto() const noexcept
    {
      return krys::HoldsAlternative<css::keywords::Auto>(_value);
    }

    KRYS_NODISCARD bool IsLengthPercentage() const noexcept
    {
      return krys::HoldsAlternative<LengthPercentage>(_value);
    }

    KRYS_NODISCARD bool IsNumber() const noexcept
    {
      return krys::HoldsAlternative<Number>(_value);
    }

    KRYS_NODISCARD Maybe<LengthPercentage::Fixed> TryFixed() const noexcept
    {
      if (auto *length = std::get_if<LengthPercentage>(&_value))
      {
        return length->TryFixed();
      }
      return {};
    }

    KRYS_NODISCARD bool IsFixed() const noexcept
    {
      if (auto *length = std::get_if<LengthPercentage>(&_value))
      {
        return length->IsFixed();
      }
      return false;
    }

    KRYS_NODISCARD bool IsCalculated() const noexcept
    {
      if (auto *length = std::get_if<LengthPercentage>(&_value))
      {
        return length->IsCalculated();
      }
      return false;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(_value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD bool operator==(const MaskBorderWidthValue &) const noexcept = default;

    KRYS_NODISCARD bool HasSameType(const MaskBorderWidthValue &other) const noexcept
    {
      return _value.index() == other._value.index();
    }

  private:
    friend struct css::traits::Blend<MaskBorderWidthValue>;

    Variant<css::keywords::Auto, LengthPercentage, Number> _value {css::keywords::Auto {}};
  };

  // <'mask-border-width'> = [ <length-percentage [0,∞]> | <number [0,∞]> | auto ]{1,4}
  // https://drafts.csswg.org/css-masking-1/#propdef-mask-border-width
  struct MaskBorderWidth
  {
    using Value = MaskBorderWidthValue;
    using Edges = css::SpaceSeparated<css::Coalescing<RectEdges<Value>>>;

    Edges Values {css::keywords::Auto {}};

    MaskBorderWidth(Edges values) noexcept : Values {krys::move(values)}
    {
    }

    MaskBorderWidth(Value top, Value right, Value bottom, Value left) noexcept
        : Values {krys::move(top), krys::move(right), krys::move(bottom), krys::move(left)}
    {
    }

    MaskBorderWidth(Value value) noexcept : Values {krys::move(value)}
    {
    }

    MaskBorderWidth(css::keywords::Auto keyword) noexcept : Values {keyword}
    {
    }

    MaskBorderWidth(Value::LengthPercentage &&lengthPercentage) noexcept
        : Values {Value {krys::move(lengthPercentage)}}
    {
    }

    MaskBorderWidth(css::UnitConstant<css::LengthUnit::Px> constant) noexcept : Values {constant}
    {
    }

    MaskBorderWidth(css::UnitConstant<css::PercentageUnit::Percentage> constant) noexcept : Values {constant}
    {
    }

    MaskBorderWidth(Value::Number number) noexcept : Values {number}
    {
    }

    MaskBorderWidth(css::UnitConstant<css::NumberUnit::Number> constant) noexcept : Values {constant}
    {
    }

    KRYS_NODISCARD bool operator==(const MaskBorderWidth &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(MaskBorderWidth, Values);
}

namespace krys::web::css
{
  template <>
  struct traits::ToComputed<computed::MaskBorderWidth>
  {
    KRYS_NODISCARD computed::MaskBorderWidth operator()(const specified::BorderImageWidth &,
                                                        const style::BuilderState &) noexcept;
  };

  template <>
  struct traits::Blend<computed::MaskBorderWidthValue>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::MaskBorderWidthValue &,
                                        const computed::MaskBorderWidthValue &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::MaskBorderWidthValue &,
                                                    const computed::MaskBorderWidthValue &) noexcept;

    KRYS_NODISCARD computed::MaskBorderWidthValue operator()(const computed::MaskBorderWidthValue &,
                                                             const computed::MaskBorderWidthValue &,
                                                             const BlendingContext &) noexcept;
  };

  template <>
  struct traits::Blend<computed::MaskBorderWidth>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::MaskBorderWidth &,
                                        const computed::MaskBorderWidth &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::MaskBorderWidth &,
                                                    const computed::MaskBorderWidth &) noexcept;

    KRYS_NODISCARD computed::MaskBorderWidth operator()(const computed::MaskBorderWidth &,
                                                        const computed::MaskBorderWidth &,
                                                        const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::MaskBorderWidth)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::MaskBorderWidthValue)

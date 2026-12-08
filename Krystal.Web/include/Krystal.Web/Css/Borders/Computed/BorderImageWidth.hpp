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
  using BorderImageWidthValueLength = css::computed::LengthPercentage<css::NonNegative>;

  // <border-image-width-value> = <length-percentage [0,∞]> | <number [0,∞]> | auto
  struct BorderImageWidthValue
  {
    using LengthPercentage = BorderImageWidthValueLength;
    using Number = css::computed::Number<css::NonNegative, float>;

    BorderImageWidthValue(css::keywords::Auto keyword) noexcept : _value {keyword}
    {
    }

    BorderImageWidthValue(LengthPercentage &&length) noexcept : _value {krys::move(length)}
    {
    }

    BorderImageWidthValue(css::UnitConstant<css::LengthUnit::Px> constant) noexcept
        : _value {LengthPercentage {constant}}
    {
    }

    BorderImageWidthValue(css::UnitConstant<css::PercentageUnit::Percentage> constant) noexcept
        : _value {LengthPercentage {constant}}
    {
    }

    BorderImageWidthValue(Number number) noexcept : _value {number}
    {
    }

    BorderImageWidthValue(css::UnitConstant<css::NumberUnit::Number> constant) noexcept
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

    KRYS_NODISCARD bool operator==(const BorderImageWidthValue &) const noexcept = default;

    KRYS_NODISCARD bool HasSameType(const BorderImageWidthValue &other) const noexcept
    {
      return _value.index() == other._value.index();
    }

  private:
    friend struct css::traits::Blend<BorderImageWidthValue>;

    Variant<css::keywords::Auto, LengthPercentage, Number> _value {Number {1}};
  };

  // <'border-image-width'> = [ <length-percentage [0,∞]> | <number [0,∞]> | auto ]{1,4}
  // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-width
  struct BorderImageWidth
  {
    using Value = BorderImageWidthValue;
    using Edges = css::SpaceSeparated<css::Coalescing<RectEdges<Value>>>;

    Edges Values {Value::Number {1}};

    BorderImageWidth(Edges values) noexcept : Values {krys::move(values)}
    {
    }

    BorderImageWidth(Value top, Value right, Value bottom, Value left) noexcept
        : Values {krys::move(top), krys::move(right), krys::move(bottom), krys::move(left)}
    {
    }

    BorderImageWidth(Value value) noexcept : Values {krys::move(value)}
    {
    }

    BorderImageWidth(css::keywords::Auto keyword) noexcept : Values {keyword}
    {
    }

    BorderImageWidth(Value::LengthPercentage &&lengthPercentage) noexcept
        : Values {Value {krys::move(lengthPercentage)}}
    {
    }

    BorderImageWidth(css::UnitConstant<css::LengthUnit::Px> constant) noexcept : Values {constant}
    {
    }

    BorderImageWidth(css::UnitConstant<css::PercentageUnit::Percentage> constant) noexcept : Values {constant}
    {
    }

    BorderImageWidth(Value::Number number) noexcept : Values {number}
    {
    }

    BorderImageWidth(css::UnitConstant<css::NumberUnit::Number> constant) noexcept : Values {constant}
    {
    }

    KRYS_NODISCARD bool operator==(const BorderImageWidth &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(BorderImageWidth, Values);
}

namespace krys::web::css
{
  template <>
  struct traits::ToComputed<computed::BorderImageWidth>
  {
    KRYS_NODISCARD computed::BorderImageWidth operator()(const specified::BorderImageWidth &,
                                                         const style::BuilderState &) noexcept;
  };

  template <>
  struct traits::Blend<computed::BorderImageWidthValue>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::BorderImageWidthValue &,
                                        const computed::BorderImageWidthValue &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::BorderImageWidthValue &,
                                                    const computed::BorderImageWidthValue &) noexcept;

    KRYS_NODISCARD computed::BorderImageWidthValue operator()(const computed::BorderImageWidthValue &,
                                                              const computed::BorderImageWidthValue &,
                                                              const BlendingContext &) noexcept;
  };

  template <>
  struct traits::Blend<computed::BorderImageWidth>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::BorderImageWidth &,
                                        const computed::BorderImageWidth &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::BorderImageWidth &,
                                                    const computed::BorderImageWidth &) noexcept;

    KRYS_NODISCARD computed::BorderImageWidth operator()(const computed::BorderImageWidth &,
                                                         const computed::BorderImageWidth &,
                                                         const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::BorderImageWidth)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::BorderImageWidthValue)

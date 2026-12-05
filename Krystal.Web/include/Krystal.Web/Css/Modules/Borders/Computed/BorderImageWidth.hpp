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

#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapper.hpp"

namespace krys::web::css::computed
{
  struct BorderImageWidthValueLength
      : css::computed::LengthWrapperBase<css::computed::LengthPercentage<css::NonNegative>>
  {
    using Base::Base;
  };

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

    BorderImageWidthValue(css::ValueLiteral<css::LengthUnit::Px> literal) noexcept
        : _value {LengthPercentage {literal}}
    {
    }

    BorderImageWidthValue(css::ValueLiteral<css::PercentageUnit::Percentage> literal) noexcept
        : _value {LengthPercentage {literal}}
    {
    }

    BorderImageWidthValue(Number number) noexcept : _value {number}
    {
    }

    BorderImageWidthValue(css::ValueLiteral<css::NumberUnit::Number> literal) noexcept
        : _value {Number {literal}}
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
    friend struct style::Blending<BorderImageWidthValue>;

    Variant<css::keywords::Auto, LengthPercentage, Number> _value {Number {1}};
  };

  // <'border-image-width'> = [ <length-percentage [0,∞]> | <number [0,∞]> | auto ]{1,4}
  // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-width
  struct BorderImageWidth
  {
    using Value = BorderImageWidthValue;
    using Edges = css::MinimallySerialisingSpaceSeparatedRectEdges<Value>;

    Edges Values {Value::Number {1}};
    bool LegacyWebkitBorderImage {false};

    BorderImageWidth(Edges values, bool legacyWebkitBorderImage = false) noexcept
        : Values {krys::move(values)}, LegacyWebkitBorderImage {legacyWebkitBorderImage}
    {
    }

    BorderImageWidth(Value top, Value right, Value bottom, Value left,
                     bool legacyWebkitBorderImage = false) noexcept
        : Values {krys::move(top), krys::move(right), krys::move(bottom), krys::move(left)},
          LegacyWebkitBorderImage {legacyWebkitBorderImage}
    {
    }

    BorderImageWidth(Value value, bool legacyWebkitBorderImage = false) noexcept
        : Values {krys::move(value)}, LegacyWebkitBorderImage {legacyWebkitBorderImage}
    {
    }

    BorderImageWidth(css::keywords::Auto keyword, bool legacyWebkitBorderImage = false) noexcept
        : Values {keyword}, LegacyWebkitBorderImage {legacyWebkitBorderImage}
    {
    }

    BorderImageWidth(Value::LengthPercentage &&lengthPercentage,
                     bool legacyWebkitBorderImage = false) noexcept
        : Values {krys::move(lengthPercentage)}, LegacyWebkitBorderImage {legacyWebkitBorderImage}
    {
    }

    BorderImageWidth(css::ValueLiteral<css::LengthUnit::Px> literal,
                     bool legacyWebkitBorderImage = false) noexcept
        : Values {literal}, LegacyWebkitBorderImage {legacyWebkitBorderImage}
    {
    }

    BorderImageWidth(css::ValueLiteral<css::PercentageUnit::Percentage> literal,
                     bool legacyWebkitBorderImage = false) noexcept
        : Values {literal}, LegacyWebkitBorderImage {legacyWebkitBorderImage}
    {
    }

    BorderImageWidth(Value::Number number, bool legacyWebkitBorderImage = false) noexcept
        : Values {number}, LegacyWebkitBorderImage {legacyWebkitBorderImage}
    {
    }

    BorderImageWidth(css::ValueLiteral<css::NumberUnit::Number> literal,
                     bool legacyWebkitBorderImage = false) noexcept
        : Values {literal}, LegacyWebkitBorderImage {legacyWebkitBorderImage}
    {
    }

    KRYS_NODISCARD bool OverridesBorderWidths() const noexcept
    {
      return LegacyWebkitBorderImage;
    }

    KRYS_NODISCARD bool operator==(const BorderImageWidth &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(BorderImageWidth, Values);
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::BorderImageWidth>
  {
    KRYS_NODISCARD css::computed::BorderImageWidth operator()(BuilderState &, const css::Value &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::BorderImageWidth>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::BorderImageWidth &) noexcept;
  };

  // MARK: - Blending

  template <>
  struct Blending<css::computed::BorderImageWidthValue>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::BorderImageWidthValue &,
                                        const css::computed::BorderImageWidthValue &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const css::computed::BorderImageWidthValue &,
                                                    const css::computed::BorderImageWidthValue &) noexcept;

    KRYS_NODISCARD static css::computed::BorderImageWidthValue
      Blend(const css::computed::BorderImageWidthValue &, const css::computed::BorderImageWidthValue &,
            const BlendingContext &) noexcept;
  };

  template <>
  struct Blending<css::computed::BorderImageWidth>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::BorderImageWidth &,
                                        const css::computed::BorderImageWidth &) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const css::computed::BorderImageWidth &,
                                                    const css::computed::BorderImageWidth &) noexcept;

    KRYS_NODISCARD static css::computed::BorderImageWidth Blend(const css::computed::BorderImageWidth &,
                                                                const css::computed::BorderImageWidth &,
                                                                const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::BorderImageWidth)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::BorderImageWidthValueLength)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::BorderImageWidthValue)

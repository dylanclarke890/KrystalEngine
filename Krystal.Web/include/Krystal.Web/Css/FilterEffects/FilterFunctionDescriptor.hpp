/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Paint/FilterFunction.hpp"
#include "Krystal.Web/Css/Color/Specified/Types/CurrentColor.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css
{
  template <KeywordId FilterFunction>
  struct CSSFilterFunctionDescriptor;

  /// @see https://drafts.csswg.org/filter-effects-1/#funcdef-filter-blur
  template <>
  struct CSSFilterFunctionDescriptor<KeywordId::Blur>
  {
    constexpr static bool IsPixelFilterFunction = true;
    constexpr static bool IsColorFilterFunction = false;

    constexpr static auto DefaultValue = LengthLiteral<> {LengthUnit::Px, 0};
    constexpr static auto InitialLengthValueForInterpolation = LengthLiteral<> {LengthUnit::Px, 0};

    constexpr static auto OperationType = krys::FilterFunction::Kind::Blur;
  };

  /// @see https://drafts.csswg.org/filter-effects-1/#funcdef-filter-brightness
  template <>
  struct CSSFilterFunctionDescriptor<KeywordId::Brightness>
  {
    constexpr static bool IsPixelFilterFunction = true;
    constexpr static bool IsColorFilterFunction = true;

    constexpr static auto DefaultValue = NumberLiteral<> {1};
    constexpr static auto InitialValueForInterpolation = NumberLiteral<> {1};

    constexpr static auto OperationType = krys::FilterFunction::Kind::Brightness;
  };

  /// @see https://drafts.csswg.org/filter-effects-1/#funcdef-filter-contrast
  template <>
  struct CSSFilterFunctionDescriptor<KeywordId::Contrast>
  {
    constexpr static bool IsPixelFilterFunction = true;
    constexpr static bool IsColorFilterFunction = true;

    constexpr static auto DefaultValue = NumberLiteral<> {1};
    constexpr static auto InitialValueForInterpolation = NumberLiteral<> {1};

    constexpr static auto OperationType = krys::FilterFunction::Kind::Contrast;
  };

  /// @see https://drafts.csswg.org/filter-effects-1/#funcdef-filter-drop-shadow
  template <>
  struct CSSFilterFunctionDescriptor<KeywordId::DropShadow>
  {
    constexpr static bool IsPixelFilterFunction = true;
    constexpr static bool IsColorFilterFunction = false;

    constexpr static auto DefaultColorValue = specified::CurrentColor {};
    constexpr static auto DefaultStdDeviationValue = LengthLiteral<> {LengthUnit::Px, 0};

    // FIXME: Expose predefined colors on Color as static members
    // constexpr static auto InitialColorValueForInterpolation = Color::TransparentBlack;
    constexpr static auto InitialLengthValueForInterpolation = LengthLiteral<> {LengthUnit::Px, 0};

    constexpr static auto OperationType = krys::FilterFunction::Kind::DropShadow;
  };

  /// @see https://drafts.csswg.org/filter-effects-1/#funcdef-filter-grayscale
  template <>
  struct CSSFilterFunctionDescriptor<KeywordId::Grayscale>
  {
    constexpr static bool IsPixelFilterFunction = true;
    constexpr static bool IsColorFilterFunction = true;

    constexpr static auto DefaultValue = NumberLiteral<> {1};
    constexpr static auto InitialValueForInterpolation = NumberLiteral<> {0};

    constexpr static auto OperationType = krys::FilterFunction::Kind::Grayscale;
  };

  /// @see https://drafts.csswg.org/filter-effects-1/#funcdef-filter-hue-rotate
  template <>
  struct CSSFilterFunctionDescriptor<KeywordId::HueRotate>
  {
    constexpr static bool IsPixelFilterFunction = true;
    constexpr static bool IsColorFilterFunction = true;

    constexpr static auto DefaultValue = AngleLiteral<> {AngleUnit::Deg, 0};
    constexpr static auto InitialValueForInterpolation = AngleLiteral<> {AngleUnit::Deg, 0};

    constexpr static auto OperationType = krys::FilterFunction::Kind::HueRotate;
  };

  /// @see https://drafts.csswg.org/filter-effects-1/#funcdef-filter-invert
  template <>
  struct CSSFilterFunctionDescriptor<KeywordId::Invert>
  {
    constexpr static bool IsPixelFilterFunction = true;
    constexpr static bool IsColorFilterFunction = true;

    constexpr static auto DefaultValue = NumberLiteral<> {1};
    constexpr static auto InitialValueForInterpolation = NumberLiteral<> {0};

    constexpr static auto OperationType = krys::FilterFunction::Kind::Invert;
  };

  /// @see https://drafts.csswg.org/filter-effects-1/#funcdef-filter-opacity
  template <>
  struct CSSFilterFunctionDescriptor<KeywordId::Opacity>
  {
    constexpr static bool IsPixelFilterFunction = true;
    constexpr static bool IsColorFilterFunction = true;

    constexpr static auto DefaultValue = NumberLiteral<> {1};
    constexpr static auto InitialValueForInterpolation = NumberLiteral<> {1};

    constexpr static auto OperationType = krys::FilterFunction::Kind::Opacity;
  };

  /// @see https://drafts.csswg.org/filter-effects-1/#funcdef-filter-saturate
  template <>
  struct CSSFilterFunctionDescriptor<KeywordId::Saturate>
  {
    constexpr static bool IsPixelFilterFunction = true;
    constexpr static bool IsColorFilterFunction = true;

    constexpr static auto DefaultValue = NumberLiteral<> {1};
    constexpr static auto InitialValueForInterpolation = NumberLiteral<> {1};

    constexpr static auto OperationType = krys::FilterFunction::Kind::Saturate;
  };

  /// @see https://drafts.csswg.org/filter-effects-1/#funcdef-filter-sepia
  template <>
  struct CSSFilterFunctionDescriptor<KeywordId::Sepia>
  {
    constexpr static bool IsPixelFilterFunction = true;
    constexpr static bool IsColorFilterFunction = true;

    constexpr static auto DefaultValue = NumberLiteral<> {1};
    constexpr static auto InitialValueForInterpolation = NumberLiteral<> {0};

    constexpr static auto OperationType = krys::FilterFunction::Kind::Sepia;
  };

  template <auto FilterFunction>
  KRYS_NODISCARD constexpr bool IsPixelFilterFunction() noexcept
  {
    return CSSFilterFunctionDescriptor<FilterFunction>::IsPixelFilterFunction;
  }

  template <auto FilterFunction>
  KRYS_NODISCARD constexpr bool IsColorFilterFunction() noexcept
  {
    return CSSFilterFunctionDescriptor<FilterFunction>::IsColorFilterFunction;
  }

  template <auto FilterFunction>
  KRYS_NODISCARD constexpr decltype(auto) FilterFunctionDefaultValue() noexcept
  {
    return CSSFilterFunctionDescriptor<FilterFunction>::DefaultValue;
  }

  template <auto FilterFunction>
  KRYS_NODISCARD constexpr decltype(auto) FilterFunctionInitialValueForInterpolation() noexcept
  {
    return CSSFilterFunctionDescriptor<FilterFunction>::InitialValueForInterpolation;
  }

  template <auto FilterFunction>
  KRYS_NODISCARD constexpr decltype(auto) FilterFunctionOperationType() noexcept
  {
    return CSSFilterFunctionDescriptor<FilterFunction>::OperationType;
  }
}

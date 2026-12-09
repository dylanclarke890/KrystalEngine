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

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/Css/Values/Computed/Concepts.hpp"
#include "Krystal.Web/Css/Values/Computed/DimensionPercentageVariant.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberForward.hpp"
#include "Krystal.Web/Css/Values/Computed/UnevaluatedCalc.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include "Krystal.Web/Css/Viewport/ZoomPrimitives.hpp"
#include <algorithm>
#include <cmath>
#include <tuple>

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::computed
{
  template <typename T>
  struct PrimitiveNumericMarkableTraits
  {
    KRYS_NODISCARD static bool IsEmptyValue(const T &value) noexcept
    {
      return value.IsEmpty();
    }

    KRYS_NODISCARD static T EmptyValue() noexcept
    {
      return T {T::EmptyValue()};
    }
  };

  /// @brief What the computed numbers with a single value have in common.
  template <typename U, css::NumericRange R, typename V>
  struct SingleValueNumeric
  {
    template <typename>
    friend struct PrimitiveNumericMarkableTraits;

    using CSS = css::specified::PrimitiveNumeric<U, R>;
    using Literal = typename CSS::Literal;
    using UnitType = typename CSS::UnitType;
    using UnitTraits = typename CSS::UnitTraits;
    using ResolvedValueType = V;
    constexpr static auto Range = R;
    constexpr static auto Kind = CSS::Kind;

    constexpr static auto Unit = UnitTraits::Canonical;
    ResolvedValueType Value {0};

    constexpr SingleValueNumeric(ResolvedValueType value) noexcept : Value {value}
    {
    }

    constexpr SingleValueNumeric(css::UnitConstant<UnitTraits::Canonical> constant) noexcept
        : Value {ClampTo<ResolvedValueType>(constant.Value)}
    {
    }

    /// @brief An `<integer>` from a number constant.
    constexpr SingleValueNumeric(css::UnitConstant<css::NumberUnit::Number> constant) noexcept
    requires SameType<U, IntegerUnit>
        : Value {ClampTo<ResolvedValueType>(constant.Value)}
    {
    }

    /// @brief A `<number>` from an integer constant.
    constexpr SingleValueNumeric(css::UnitConstant<css::IntegerUnit::Integer> constant) noexcept
    requires SameType<U, NumberUnit>
        : Value {ClampTo<ResolvedValueType>(constant.Value)}
    {
    }

    KRYS_NODISCARD constexpr bool IsZero() const noexcept
    requires(Range.Min <= 0 && Range.Max >= 0)
    {
      return !Value;
    }

    KRYS_NODISCARD constexpr bool IsKnownZero() const noexcept
    requires(Range.Min <= 0 && Range.Max >= 0)
    {
      return IsZero();
    }

    KRYS_NODISCARD constexpr bool IsPositive() const noexcept
    requires(Range.Max > 0)
    {
      return Value > 0;
    }

    KRYS_NODISCARD constexpr bool IsPositiveOrZero() const noexcept
    requires(Range.Max >= 0)
    {
      return Value >= 0;
    }

    KRYS_NODISCARD constexpr bool IsNegative() const noexcept
    requires(Range.Min < 0)
    {
      return Value < 0;
    }

    KRYS_NODISCARD constexpr bool operator==(const SingleValueNumeric &) const noexcept = default;

    KRYS_NODISCARD constexpr bool operator==(ResolvedValueType other) const noexcept
    {
      return Value == other;
    }

    KRYS_NODISCARD constexpr auto operator<=>(const SingleValueNumeric &) const noexcept = default;

  private:
    // Markable is supported for numeric values that have free bits. These currently include:
    //  - any floating point value (using NaN).
    //  - any numeric value where the minimum allowed value is greater than 0 (using 0).
    //  - any numeric value where the minimum allowed value is equal to 0 and the minimum representable value
    //    is not zero (using -1).
    KRYS_NODISCARD consteval static ResolvedValueType EmptyValue() noexcept
    {
      if constexpr (FloatingPoint<ResolvedValueType>)
      {
        return Limits<ResolvedValueType>::quiet_NaN();
      }
      else if constexpr (Range.Min > 0)
      {
        return 0;
      }
      else if constexpr (Range.Min == 0 && Limits<ResolvedValueType>::min() != 0)
      {
        return -1;
      }
    }

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      if constexpr (FloatingPoint<ResolvedValueType>)
      {
        return std::isnan(Value);
      }
      else
      {
        return Value == EmptyValue();
      }
    }
  };

  // Default implementation of `PrimitiveNumeric` for non-composite numeric types.
  template <typename U, css::NumericRange R, typename V>
  struct PrimitiveNumeric : SingleValueNumeric<U, R, V>
  {
    using SingleValueNumeric<U, R, V>::SingleValueNumeric;
  };

  /// @brief A length. Its value is only for `ResolveZoom` and `UnresolvedValue`, so that reading one takes
  /// the zoom into account.
  template <css::NumericRange R, typename V>
  struct PrimitiveNumeric<LengthUnit, R, V> : SingleValueNumeric<LengthUnit, R, V>
  {
  private:
    using Base = SingleValueNumeric<LengthUnit, R, V>;
    using Base::Value;

  public:
    using Base::Base;

    KRYS_NODISCARD constexpr auto ResolveZoom(style::ZoomNeeded) const noexcept
    requires(R.ZoomOptions == css::NumericRangeZoomOptions::Default)
    {
      return Value;
    }

    KRYS_NODISCARD constexpr auto ResolveZoom(style::ZoomFactor zoom) const noexcept
    requires(R.ZoomOptions == css::NumericRangeZoomOptions::Unzoomed)
    {
      return Value * zoom.Value;
    }

    KRYS_NODISCARD constexpr auto UnresolvedValue() const noexcept
    {
      return Value;
    }
  };

  // Specialization of `PrimitiveNumeric` for composite dimension-percentage types.
  template <css::CompositeUnitEnum U, css::NumericRange R, typename V>
  struct PrimitiveNumeric<U, R, V>
      : DimensionPercentageVariant<
          PrimitiveNumeric<std::tuple_element_t<0, typename css::UnitTraits<U>::Composite>, R, V>,
          PrimitiveNumeric<PercentageUnit, R, V>, UnevaluatedCalc<css::specified::PrimitiveNumeric<U, R>>,
          false>
  {
    using CSS = css::specified::PrimitiveNumeric<U, R>;
    using Literal = typename CSS::Literal;
    using UnitType = typename CSS::UnitType;
    using UnitTraits = typename CSS::UnitTraits;
    using ResolvedValueType = V;
    constexpr static auto Range = R;
    constexpr static auto Kind = CSS::Kind;

    // Only `float` fits in a `CompactVariant`.
    static_assert(SameType<ResolvedValueType, float>);

    using Dimension = PrimitiveNumeric<std::tuple_element_t<0, typename UnitTraits::Composite>, R, V>;
    using Percentage = PrimitiveNumeric<PercentageUnit, R, V>;
    using Calc = UnevaluatedCalc<CSS>;
    using Alternatives = DimensionPercentageVariant<Dimension, Percentage, Calc, false>;

    using Alternatives::Alternatives;

    template <typename T>
    KRYS_NODISCARD T get() const noexcept
    {
      return this->SwitchOn([]<SameType<T> TAlternative>(const TAlternative &alternative) -> T
                            { return alternative; }, [](const auto &) -> T { krys_unreachable(); });
    }

    KRYS_NODISCARD bool operator==(const PrimitiveNumeric &) const noexcept = default;
  };

  template <typename T>
  KRYS_NODISCARD T get(const DimensionPercentageNumeric auto &dimensionPercentage) noexcept
  {
    return dimensionPercentage.template get<T>();
  }
}

namespace krys::web::css::traits
{
  // Defined in NumberConversion.hpp.
  template <computed::Numeric T>
  struct ToComputed<T>;

  template <specified::Numeric T>
  struct ToSpecified<T>;

  // Defined in NumberBlending.hpp.
  template <computed::NonCompositeNumeric T>
  struct Blend<T>;

  template <computed::LengthPercentageNumeric T>
  struct Blend<T>;
}

namespace krys::web::css
{
  /// @brief The computed type of a specified number, and any other type itself.
  template <typename T>
  struct ComputedNumericMapping
  {
    using type = T;
  };

  template <typename U, NumericRange R>
  struct ComputedNumericMapping<specified::PrimitiveNumeric<U, R>>
  {
    using type = computed::PrimitiveNumeric<U, R, computed::DefaultValueType<U>>;
  };

  /// @brief Specified numbers, which have a computed type of their own.
  template <typename T>
  concept HasComputedNumeric = !SameType<typename ComputedNumericMapping<T>::type, T>;

  // The context is for every member, so it's never forwarded.
  // NOLINTBEGIN(cppcoreguidelines-missing-std-forward)

  /// @brief What the specified number @p value computes to. Other values need their type given.
  template <HasComputedNumeric TValue, typename... TContext>
  KRYS_NODISCARD auto ToComputed(const TValue &value, TContext &&...context) noexcept
  {
    return ToComputed<typename ComputedNumericMapping<TValue>::type>(value, context...);
  }

  /// @brief The specified number for the computed @p value.
  template <computed::Numeric TValue>
  KRYS_NODISCARD auto ToSpecified(const TValue &value, const RenderStyle &style) noexcept
  {
    return ToSpecified<typename TValue::CSS>(value, style);
  }

  // NOLINTEND(cppcoreguidelines-missing-std-forward)
}

namespace krys
{
  template <typename U, web::css::NumericRange R, typename V>
  requires(!web::css::CompositeUnitEnum<U>)
  struct MarkableTraits<web::css::computed::PrimitiveNumeric<U, R, V>>
      : web::css::computed::PrimitiveNumericMarkableTraits<web::css::computed::PrimitiveNumeric<U, R, V>>
  {
  };
}

namespace krys::web::css
{
  template <CompositeUnitEnum U, NumericRange R, typename V>
  constexpr inline auto TreatAsVariantLike<computed::PrimitiveNumeric<U, R, V>> = true;
}

namespace krys::web::css::computed
{
  /// @brief A `<number>` or a `<percentage>`, which computes to the number it's the same as.
  template <css::NumericRange nR = css::All, css::NumericRange pR = nR, typename V = double>
  struct NumberOrPercentageResolvedToNumber
  {
    using Number = Number<nR, V>;
    using Percentage = Percentage<pR, V>;

    Number Value {0};

    constexpr NumberOrPercentageResolvedToNumber(Number number) noexcept : Value {number}
    {
    }

    constexpr NumberOrPercentageResolvedToNumber(Percentage percentage) noexcept
        : Value {percentage.Value / static_cast<V>(100)}
    {
    }

    constexpr NumberOrPercentageResolvedToNumber(typename Number::ResolvedValueType value) noexcept
        : NumberOrPercentageResolvedToNumber {Number {value}}
    {
    }

    constexpr NumberOrPercentageResolvedToNumber(css::UnitConstant<css::NumberUnit::Number> constant) noexcept
        : NumberOrPercentageResolvedToNumber {Number {constant}}
    {
    }

    constexpr NumberOrPercentageResolvedToNumber(
      css::UnitConstant<css::PercentageUnit::Percentage> constant) noexcept
        : NumberOrPercentageResolvedToNumber {Percentage {constant}}
    {
    }

    KRYS_NODISCARD constexpr bool IsZero() const noexcept
    {
      return Value.IsZero();
    }

    KRYS_NODISCARD constexpr bool
      operator==(const NumberOrPercentageResolvedToNumber &) const noexcept = default;

    KRYS_NODISCARD constexpr bool operator==(typename Number::ResolvedValueType other) const noexcept
    {
      return Value.Value == other;
    }
  };
}

namespace krys::web::css
{
  template <auto nR, auto pR>
  struct ComputedNumericMapping<specified::NumberOrPercentage<nR, pR>>
  {
    using type = computed::NumberOrPercentageResolvedToNumber<nR, pR>;
  };
}

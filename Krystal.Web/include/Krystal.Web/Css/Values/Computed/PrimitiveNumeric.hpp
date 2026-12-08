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
#include "Krystal.Core/Types/CompactVariant.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/Css/Values/Computed/Concepts.hpp"
#include "Krystal.Web/Css/Values/Computed/PrimitiveNumericForward.hpp"
#include "Krystal.Web/Css/Values/Computed/UnevaluatedCalc.hpp"
#include "Krystal.Web/Css/Values/Specified/PrimitiveNumeric.hpp"
#include "Krystal.Web/Css/Viewport/ZoomPrimitives.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"
#include <algorithm>
#include <cmath>
#include <tuple>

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
      return T(NumericEmptyToken {});
    }
  };

  // Default implementation of `PrimitiveNumeric` for non-composite numeric types.
  template <typename U, css::Range R, typename V>
  struct PrimitiveNumeric
  {
    template <typename>
    friend struct PrimitiveNumericMarkableTraits;

    using CSS = css::specified::PrimitiveNumeric<U, R>;
    using Raw = typename CSS::Raw;
    using UnitType = typename CSS::UnitType;
    using UnitTraits = typename CSS::UnitTraits;
    using ResolvedValueType = V;
    constexpr static auto Range = R;
    constexpr static auto Category = CSS::Category;

    constexpr static auto Unit = UnitTraits::Canonical;
    ResolvedValueType Value {0};

    constexpr PrimitiveNumeric(ResolvedValueType value) noexcept : Value {value}
    {
    }

    constexpr PrimitiveNumeric(css::ValueLiteral<UnitTraits::Canonical> literal) noexcept
        : Value {ClampTo<ResolvedValueType>(literal.Value)}
    {
    }

    /// @brief An `<integer>` from a number literal.
    constexpr PrimitiveNumeric(css::ValueLiteral<css::NumberUnit::Number> literal) noexcept
    requires SameType<U, IntegerUnit>
        : Value {ClampTo<ResolvedValueType>(literal.Value)}
    {
    }

    /// @brief A `<number>` from an integer literal.
    constexpr PrimitiveNumeric(css::ValueLiteral<css::IntegerUnit::Integer> literal) noexcept
    requires SameType<U, NumberUnit>
        : Value {ClampTo<ResolvedValueType>(literal.Value)}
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

    KRYS_NODISCARD constexpr bool IsKnownPositive() const noexcept
    requires(Range.Max > 0)
    {
      return IsPositive();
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

    KRYS_NODISCARD constexpr bool IsKnownNegative() const noexcept
    requires(Range.Min < 0)
    {
      return IsNegative();
    }

    KRYS_NODISCARD constexpr bool operator==(const PrimitiveNumeric &) const noexcept = default;

    KRYS_NODISCARD constexpr bool operator==(ResolvedValueType other) const noexcept
    {
      return Value == other;
    }

    KRYS_NODISCARD constexpr auto operator<=>(const PrimitiveNumeric &) const noexcept = default;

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

    explicit PrimitiveNumeric(NumericEmptyToken) noexcept : Value {EmptyValue()}
    {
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

  // Specialization of `PrimitiveNumeric` for `css::Length` types.
  template <css::Range R, typename V>
  struct PrimitiveNumeric<LengthUnit, R, V>
  {
    template <typename>
    friend struct PrimitiveNumericMarkableTraits;

    using CSS = css::specified::PrimitiveNumeric<LengthUnit, R>;
    using Raw = typename CSS::Raw;
    using UnitType = typename CSS::UnitType;
    using UnitTraits = typename CSS::UnitTraits;
    using ResolvedValueType = V;
    constexpr static auto Range = R;
    constexpr static auto Category = CSS::Category;

    constexpr static auto Unit = UnitTraits::Canonical;

  private:
    ResolvedValueType _value {0};

  public:
    constexpr PrimitiveNumeric(ResolvedValueType value) noexcept : _value {value}
    {
    }

    constexpr PrimitiveNumeric(css::ValueLiteral<UnitTraits::Canonical> literal) noexcept
        : _value {ClampTo<ResolvedValueType>(literal.Value)}
    {
    }

    KRYS_NODISCARD constexpr auto ResolveZoom(style::ZoomNeeded) const noexcept
    requires(Range.ZoomOptions == css::RangeZoomOptions::Default)
    {
      return _value;
    }

    KRYS_NODISCARD constexpr auto ResolveZoom(style::ZoomFactor zoom) const noexcept
    requires(Range.ZoomOptions == css::RangeZoomOptions::Unzoomed)
    {
      return _value * zoom.Value;
    }

    KRYS_NODISCARD constexpr auto UnresolvedValue() const noexcept
    {
      return _value;
    }

    KRYS_NODISCARD constexpr bool IsZero() const noexcept
    requires(Range.Min <= 0 && Range.Max >= 0)
    {
      return !_value;
    }

    KRYS_NODISCARD constexpr bool IsKnownZero() const noexcept
    requires(Range.Min <= 0 && Range.Max >= 0)
    {
      return IsZero();
    }

    KRYS_NODISCARD constexpr bool IsPositive() const noexcept
    requires(Range.Max > 0)
    {
      return _value > 0;
    }

    KRYS_NODISCARD constexpr bool IsKnownPositive() const noexcept
    requires(Range.Max > 0)
    {
      return IsPositive();
    }

    KRYS_NODISCARD constexpr bool IsPositiveOrZero() const noexcept
    requires(Range.Max >= 0)
    {
      return _value >= 0;
    }

    KRYS_NODISCARD constexpr bool IsNegative() const noexcept
    requires(Range.Min < 0)
    {
      return _value < 0;
    }

    KRYS_NODISCARD constexpr bool IsKnownNegative() const noexcept
    requires(Range.Min < 0)
    {
      return IsNegative();
    }

    KRYS_NODISCARD constexpr bool operator==(const PrimitiveNumeric &) const noexcept = default;

    KRYS_NODISCARD constexpr auto operator<=>(const PrimitiveNumeric &) const noexcept = default;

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

    explicit PrimitiveNumeric(NumericEmptyToken) noexcept : _value {EmptyValue()}
    {
    }

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      if constexpr (FloatingPoint<ResolvedValueType>)
      {
        return std::isnan(_value);
      }
      else
      {
        return _value == EmptyValue();
      }
    }
  };

  // Specialization of `PrimitiveNumeric` for composite dimension-percentage types.
  template <css::CompositeUnitEnum U, css::Range R, typename V>
  struct PrimitiveNumeric<U, R, V>
  {
    using CSS = css::specified::PrimitiveNumeric<U, R>;
    using Raw = typename CSS::Raw;
    using UnitType = typename CSS::UnitType;
    using UnitTraits = typename CSS::UnitTraits;
    using ResolvedValueType = V;
    constexpr static auto Range = R;
    constexpr static auto Category = CSS::Category;

    // Composite types only currently support float as the `ResolvedValueType`, allowing unconditional use of
    // `CompactVariant`.
    static_assert(SameType<ResolvedValueType, float>);

    using Dimension = PrimitiveNumeric<std::tuple_element_t<0, typename UnitTraits::Composite>, R, V>;
    using Percentage = PrimitiveNumeric<PercentageUnit, R, V>;
    using Calc = UnevaluatedCalc<CSS>;
    using Representation = CompactVariant<Dimension, Percentage, Calc>;

  private:
    Representation _value;

  public:
    PrimitiveNumeric(Dimension dimension) noexcept : _value {krys::move(dimension)}
    {
    }

    PrimitiveNumeric(Percentage percentage) noexcept : _value {krys::move(percentage)}
    {
    }

    PrimitiveNumeric(Calc calc) noexcept : _value {krys::move(calc)}
    {
    }

    PrimitiveNumeric(css::ValueLiteral<Dimension::UnitTraits::Canonical> literal) noexcept
        : _value {Dimension {literal}}
    {
    }

    PrimitiveNumeric(css::ValueLiteral<Percentage::UnitTraits::Canonical> literal) noexcept
        : _value {Percentage {literal}}
    {
    }

    KRYS_NODISCARD constexpr size_t index() const noexcept
    {
      return _value.index();
    }

    template <typename T>
    KRYS_NODISCARD constexpr bool HoldsAlternative() const noexcept
    {
      return krys::HoldsAlternative<T>(_value);
    }

    template <size_t I>
    KRYS_NODISCARD constexpr bool HoldsAlternative() const noexcept
    {
      return krys::HoldsAlternative<I>(_value);
    }

    template <typename T>
    KRYS_NODISCARD T get() const noexcept
    {
      return krys::SwitchOn(
        _value, []<SameType<T> U>(const U &alternative) -> T { return alternative; },
        [](const auto &) -> T { krys_unreachable(); });
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...functors) const noexcept
    {
      return krys::SwitchOn(_value, std::forward<F>(functors)...);
    }

    KRYS_NODISCARD constexpr bool IsKnownZero() const noexcept
    requires(Range.Min <= 0 && Range.Max >= 0)
    {
      return krys::SwitchOn(
        _value, []<css::HasIsZero T>(const T &alternative) { return alternative.IsZero(); },
        [](const auto &) { return false; });
    }

    KRYS_NODISCARD bool operator==(const PrimitiveNumeric &) const noexcept = default;
  };

  template <typename T>
  KRYS_NODISCARD T get(const DimensionPercentageNumeric auto &dimensionPercentage) noexcept
  {
    return dimensionPercentage.template get<T>();
  }
}

namespace krys::web::css
{
  // Defined in NumericTypesConversions.hpp.
  template <computed::Numeric T>
  struct ToComputed<T>;

  template <specified::Numeric T>
  struct ToSpecified<T>;

  // Defined in NumericTypesBlending.hpp.
  template <computed::Numeric T>
  struct Blending<T>;

  template <auto R, typename V>
  struct Blending<computed::LengthPercentage<R, V>>;

  /// @brief The computed type of a specified number, and any other type itself.
  template <typename T>
  struct ComputedNumericMapping
  {
    using type = T;
  };

  template <typename U, Range R>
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
  KRYS_NODISCARD auto ConvertToComputed(const TValue &value, TContext &&...context) noexcept
  {
    return ConvertToComputed<typename ComputedNumericMapping<TValue>::type>(value, context...);
  }

  /// @brief The specified number for the computed @p value.
  template <computed::Numeric TValue>
  KRYS_NODISCARD auto ConvertToSpecified(const TValue &value, const RenderStyle &style) noexcept
  {
    return ConvertToSpecified<typename TValue::CSS>(value, style);
  }

  // NOLINTEND(cppcoreguidelines-missing-std-forward)
}

namespace krys
{
  template <typename U, web::css::Range R, typename V>
  requires(!web::css::CompositeUnitEnum<U>)
  struct MarkableTraits<web::css::computed::PrimitiveNumeric<U, R, V>>
      : web::css::computed::PrimitiveNumericMarkableTraits<web::css::computed::PrimitiveNumeric<U, R, V>>
  {
  };
}

namespace krys::web::css
{
  template <CompositeUnitEnum U, Range R, typename V>
  constexpr inline auto TreatAsVariantLike<computed::PrimitiveNumeric<U, R, V>> = true;
}

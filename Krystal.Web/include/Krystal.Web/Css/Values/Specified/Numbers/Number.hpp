/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Concepts.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericLiteral.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericStorage.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css
{
  template <typename U, NumericRange R>
  struct traits::Shape<specified::PrimitiveNumeric<U, R>> : traits::VariantShape
  {
  };
}

namespace krys::web::css::specified
{
  /// @brief A number in the units @p U and the range @p R: one that was written out, or a `calc()`.
  template <typename U, NumericRange R>
  struct PrimitiveNumeric
  {
    using Literal = NumericLiteral<U, R>;
    using Calc = UnevaluatedCalc<Literal>;
    using UnitType = U;
    using UnitTraits = css::UnitTraits<U>;

    constexpr static auto Range = R;
    constexpr static auto Kind = UnitTraits::Kind;

  private:
    // The tag is the unit, and 0 for a calculation.
    NumericStorage _storage;

  public:
    PrimitiveNumeric(Literal literal) noexcept : _storage {ToUnderlying(literal.Unit), literal.Value}
    {
    }

    PrimitiveNumeric(Calc calc) noexcept : _storage {uint8 {0}, calc.Calc()}
    {
    }

    /// @brief The number @p storage has, the tag of which is a unit.
    explicit PrimitiveNumeric(NumericStorage storage) noexcept : _storage {krys::move(storage)}
    {
    }

    template <typename T>
    requires(Integral<T> || FloatingPoint<T>)
    PrimitiveNumeric(T value) noexcept
    requires(requires {
      { Literal(value) };
    })
        : PrimitiveNumeric {Literal {value}}
    {
    }

    template <typename T>
    requires(Integral<T> || FloatingPoint<T>)
    PrimitiveNumeric(UnitEnum auto unit, T value) noexcept
    requires(requires {
      { Literal(unit, value) };
    })
        : PrimitiveNumeric {Literal {unit, static_cast<double>(value)}}
    {
    }

    template <UnitEnum E, E UnitValue>
    PrimitiveNumeric(UnitConstant<UnitValue> value) noexcept
    requires(requires {
      { Literal(value) };
    })
        : PrimitiveNumeric {Literal {value}}
    {
    }

    KRYS_NODISCARD bool operator==(const PrimitiveNumeric &) const noexcept = default;

    template <IsNumericLiteral T>
    requires(SameType<T, Literal> || NestedUnitEnumOf<typename T::UnitType, U>)
    KRYS_NODISCARD bool operator==(const T &other) const noexcept
    {
      return IsLiteral() && AsLiteral() == other;
    }

    template <UnitEnum E, E UnitValue>
    requires(SameType<E, U> || NestedUnitEnumOf<E, U>)
    KRYS_NODISCARD bool operator==(const UnitConstant<UnitValue> &other) const noexcept
    {
      return IsLiteral() && AsLiteral() == other;
    }

    KRYS_NODISCARD const NumericStorage &Storage() const noexcept
    {
      return _storage;
    }

    KRYS_NODISCARD Maybe<Literal> GetLiteral() const noexcept
    {
      return IsLiteral() ? Maybe<Literal> {AsLiteral()} : null;
    }

    KRYS_NODISCARD Maybe<Calc> GetCalc() const noexcept
    {
      return IsCalc() ? Maybe<Calc> {AsCalc()} : null;
    }

    template <SameAsAnyOf<Literal, Calc> T>
    KRYS_NODISCARD bool HoldsAlternative() const noexcept
    {
      return SameType<T, Calc> ? IsCalc() : IsLiteral();
    }

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);
      if (IsCalc())
      {
        return visitor(AsCalc());
      }
      return visitor(AsLiteral());
    }

    KRYS_NODISCARD bool IsKnownZero() const noexcept
    {
      return IsLiteral() && _storage.Number() == 0;
    }

    KRYS_NODISCARD bool IsKnownNotZero() const noexcept
    {
      return IsLiteral() && _storage.Number() != 0;
    }

    KRYS_NODISCARD bool IsLiteral() const noexcept
    {
      return !IsCalc() && !IsEmpty();
    }

    KRYS_NODISCARD bool IsCalc() const noexcept
    {
      return _storage.IsCalc();
    }

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return _storage.Tag() == NumericStorage::EmptyTag;
    }

  private:
    KRYS_NODISCARD Literal AsLiteral() const noexcept
    {
      krys_debug_assert(IsLiteral());
      return Literal {static_cast<U>(_storage.Tag()), _storage.Number()};
    }

    KRYS_NODISCARD Calc AsCalc() const noexcept
    {
      krys_debug_assert(IsCalc());
      return Calc {_storage.Calc()};
    }
  };

  template <NumericRange R = All>
  using Integer = PrimitiveNumeric<IntegerUnit, R>;

  template <NumericRange R = All>
  using Number = PrimitiveNumeric<NumberUnit, R>;

  template <NumericRange R = All>
  using Percentage = PrimitiveNumeric<PercentageUnit, R>;

  template <NumericRange R = All>
  using Angle = PrimitiveNumeric<AngleUnit, R>;

  template <NumericRange R = All>
  using Length = PrimitiveNumeric<LengthUnit, R>;

  template <NumericRange R = All>
  using Time = PrimitiveNumeric<TimeUnit, R>;

  template <NumericRange R = All>
  using Frequency = PrimitiveNumeric<FrequencyUnit, R>;

  template <NumericRange R = NonNegative>
  using Resolution = PrimitiveNumeric<ResolutionUnit, R>;

  template <NumericRange R = All>
  using Flex = PrimitiveNumeric<FlexUnit, R>;

  template <NumericRange R = All>
  using AnglePercentage = PrimitiveNumeric<AnglePercentageUnit, R>;

  template <NumericRange R = All>
  using LengthPercentage = PrimitiveNumeric<LengthPercentageUnit, R>;
}

// What properties does this value rely on (eg, font-size for em units)?
namespace krys::web::css::traits
{
  // Most unit types have no dependencies.
  template <UnitEnum Unit>
  struct CollectDependencies<Unit>
  {
    constexpr void operator()(ComputedStyleDependencies &, Unit) noexcept
    {
      // Nothing to do.
    }
  };

  // Let composite units dispatch to their component parts.
  template <CompositeUnitEnum Unit>
  struct CollectDependencies<Unit>
  {
    constexpr void operator()(ComputedStyleDependencies &dependencies, Unit unit) noexcept
    {
      SwitchOnUnitType(unit, [&](auto unit) { css::CollectDependencies(dependencies, unit); });
    }
  };

  // The one leaf unit type that does need to do work is `LengthUnit`.
  template <>
  struct CollectDependencies<LengthUnit>
  {
    void operator()(ComputedStyleDependencies &, LengthUnit) noexcept;
  };

  // Dependencies are based only on the unit; primitives to dispatch to the unit type analysis.
  template <IsNumericLiteral TLiteral>
  struct CollectDependencies<TLiteral>
  {
    constexpr void operator()(ComputedStyleDependencies &dependencies, const TLiteral &value) noexcept
    {
      css::CollectDependencies(dependencies, value.Unit);
    }
  };
}

namespace krys
{
  template <typename U, web::css::NumericRange R>
  struct MarkableTraits<web::css::specified::PrimitiveNumeric<U, R>>
  {
    using Number = web::css::specified::PrimitiveNumeric<U, R>;
    using Storage = web::css::specified::NumericStorage;

    KRYS_NODISCARD static bool IsEmptyValue(const Number &value) noexcept
    {
      return value.IsEmpty();
    }

    KRYS_NODISCARD static Number EmptyValue() noexcept
    {
      return Number {Storage {Storage::EmptyTag, 0.0}};
    }
  };
}

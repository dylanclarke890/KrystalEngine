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
#include "Krystal.Web/Css/Values/NumericRaw.hpp"
#include "Krystal.Web/Css/Values/Range.hpp"
#include "Krystal.Web/Css/Values/Specified/Concepts.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericStorage.hpp"
#include "Krystal.Web/Css/Values/Specified/PrimitiveKeywordList.hpp"

namespace krys::web::css
{
  template <typename U, Range R>
  constexpr inline auto TreatAsVariantLike<specified::PrimitiveNumeric<U, R>> = true;
}

namespace krys::web::css::specified
{
  /// @brief A number in the units @p U and the range @p R: one that was written out, or a `calc()`.
  template <typename U, Range R>
  struct PrimitiveNumeric
  {
    using Raw = PrimitiveNumericRaw<U, R>;
    using Calc = UnevaluatedCalc<Raw>;
    using UnitType = U;
    using UnitTraits = css::UnitTraits<U>;

    constexpr static auto Range = R;
    constexpr static auto Category = UnitTraits::Category;

  private:
    // The tag is the unit, and 0 for a calculation.
    NumericStorage _storage;

  public:
    PrimitiveNumeric(Raw raw) noexcept : _storage {ToUnderlying(raw.Unit), raw.Value}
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
      { Raw(value) };
    })
        : PrimitiveNumeric {Raw {value}}
    {
    }

    template <typename T>
    requires(Integral<T> || FloatingPoint<T>)
    PrimitiveNumeric(UnitEnum auto unit, T value) noexcept
    requires(requires {
      { Raw(unit, value) };
    })
        : PrimitiveNumeric {Raw {unit, static_cast<double>(value)}}
    {
    }

    template <UnitEnum E, E UnitValue>
    PrimitiveNumeric(ValueLiteral<UnitValue> value) noexcept
    requires(requires {
      { Raw(value) };
    })
        : PrimitiveNumeric {Raw {value}}
    {
    }

    KRYS_NODISCARD bool operator==(const PrimitiveNumeric &) const noexcept = default;

    template <NumericRaw T>
    requires(SameType<T, Raw> || NestedUnitEnumOf<typename T::UnitType, U>)
    KRYS_NODISCARD bool operator==(const T &other) const noexcept
    {
      return IsRaw() && AsRaw() == other;
    }

    template <UnitEnum E, E UnitValue>
    requires(SameType<E, U> || NestedUnitEnumOf<E, U>)
    KRYS_NODISCARD bool operator==(const ValueLiteral<UnitValue> &other) const noexcept
    {
      return IsRaw() && AsRaw() == other;
    }

    KRYS_NODISCARD const NumericStorage &Storage() const noexcept
    {
      return _storage;
    }

    KRYS_NODISCARD Maybe<Raw> GetRaw() const noexcept
    {
      return IsRaw() ? Maybe<Raw> {AsRaw()} : null;
    }

    KRYS_NODISCARD Maybe<Calc> GetCalc() const noexcept
    {
      return IsCalc() ? Maybe<Calc> {AsCalc()} : null;
    }

    template <OneOf<Raw, Calc> T>
    KRYS_NODISCARD bool HoldsAlternative() const noexcept
    {
      return SameType<T, Calc> ? IsCalc() : IsRaw();
    }

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);
      if (IsCalc())
      {
        return visitor(AsCalc());
      }
      return visitor(AsRaw());
    }

    KRYS_NODISCARD bool IsKnownZero() const noexcept
    {
      return IsRaw() && _storage.Number() == 0;
    }

    KRYS_NODISCARD bool IsKnownNotZero() const noexcept
    {
      return IsRaw() && _storage.Number() != 0;
    }

    KRYS_NODISCARD bool IsRaw() const noexcept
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
    KRYS_NODISCARD Raw AsRaw() const noexcept
    {
      krys_debug_assert(IsRaw());
      return Raw {static_cast<U>(_storage.Tag()), _storage.Number()};
    }

    KRYS_NODISCARD Calc AsCalc() const noexcept
    {
      krys_debug_assert(IsCalc());
      return Calc {_storage.Calc()};
    }
  };

  template <Range R = All>
  using Integer = PrimitiveNumeric<IntegerUnit, R>;

  template <Range R = All>
  using Number = PrimitiveNumeric<NumberUnit, R>;

  template <Range R = All>
  using Percentage = PrimitiveNumeric<PercentageUnit, R>;

  template <Range R = All>
  using Angle = PrimitiveNumeric<AngleUnit, R>;

  template <Range R = All>
  using Length = PrimitiveNumeric<LengthUnit, R>;

  template <Range R = All>
  using Time = PrimitiveNumeric<TimeUnit, R>;

  template <Range R = All>
  using Frequency = PrimitiveNumeric<FrequencyUnit, R>;

  template <Range R = NonNegative>
  using Resolution = PrimitiveNumeric<ResolutionUnit, R>;

  template <Range R = All>
  using Flex = PrimitiveNumeric<FlexUnit, R>;

  template <Range R = All>
  using AnglePercentage = PrimitiveNumeric<AnglePercentageUnit, R>;

  template <Range R = All>
  using LengthPercentage = PrimitiveNumeric<LengthPercentageUnit, R>;
}

namespace krys
{
  template <typename U, web::css::Range R>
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

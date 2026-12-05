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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumeric.hpp"

namespace krys::web::css::specified
{
  template <Numeric, PrimitiveKeyword...>
  struct PrimitiveNumericOrKeyword;
}

namespace krys
{
  template <typename N, typename... Ks>
  struct MarkableTraits<krys::web::css::specified::PrimitiveNumericOrKeyword<N, Ks...>>;
}

namespace krys::web::css::specified
{
  // MARK: Primitive Numeric or Keyword

  template <Numeric NumericType, PrimitiveKeyword... Ks>
  struct PrimitiveNumericOrKeyword
  {
    friend struct krys::MarkableTraits<PrimitiveNumericOrKeyword>;

    using Raw = typename NumericType::Raw;
    using Calc = typename NumericType::Calc;
    using UnitType = typename NumericType::UnitType;
    using UnitTraits = typename NumericType::UnitTraits;
    using ResolvedValueType = typename NumericType::ResolvedValueType;
    using Data = PrimitiveData<NumericType, Ks...>;
    using Index = typename Data::Index;
    using Keywords = typename Data::Keywords;
    constexpr static auto Range = NumericType::Range;
    constexpr static auto Category = NumericType::Category;

  private:
    Data _data;

  public:
    // MARK: Constructors

    PrimitiveNumericOrKeyword(Raw raw) noexcept : _data {raw}
    {
    }

    PrimitiveNumericOrKeyword(Calc calc) noexcept : _data {krys::move(calc)}
    {
    }

    template <typename T>
    requires(Integral<T> || FloatingPoint<T>)
    PrimitiveNumericOrKeyword(T value) noexcept
    requires(requires {
      { Raw(value) };
    })
        : _data {Raw {value}}
    {
    }

    template <typename T>
    requires(Integral<T> || FloatingPoint<T>)
    PrimitiveNumericOrKeyword(UnitEnum auto unit, T value) noexcept
    requires(requires {
      { Raw(unit, value) };
    })
        : _data {Raw {unit, value}}
    {
    }

    template <UnitEnum E, E UnitValue>
    PrimitiveNumericOrKeyword(ValueLiteral<UnitValue> value) noexcept
    requires(requires {
      { Raw(value) };
    })
        : _data {Raw {value}}
    {
    }

    template <typename... U>
    PrimitiveNumericOrKeyword(Variant<U...> &&variant) noexcept
        : _data {krys::SwitchOn(
            krys::move(variant), [](NumericType &&numeric) { return Data {krys::move(numeric._data)}; },
            [](ValidKeywordForList<Keywords> auto keyword) { return Data {keyword}; })}
    {
    }

    // MARK: Copy/Move Construction/Assignment

    PrimitiveNumericOrKeyword(const PrimitiveNumericOrKeyword &other) noexcept = default;

    PrimitiveNumericOrKeyword(PrimitiveNumericOrKeyword &&other) noexcept : _data {krys::move(other._data)}
    {
    }

    PrimitiveNumericOrKeyword &operator=(const PrimitiveNumericOrKeyword &other) noexcept = default;

    PrimitiveNumericOrKeyword &operator=(PrimitiveNumericOrKeyword &&other) noexcept
    {
      _data = krys::move(other._data);
      return *this;
    }

    // MARK: Construction/Assignment from `NumericType`

    PrimitiveNumericOrKeyword(const NumericType &other) noexcept : _data {other._data}
    {
    }

    PrimitiveNumericOrKeyword(NumericType &&other) noexcept : _data {krys::move(other._data)}
    {
    }

    PrimitiveNumericOrKeyword &operator=(const NumericType &other) noexcept
    {
      _data = other._data;
      return *this;
    }

    PrimitiveNumericOrKeyword &operator=(NumericType &&other) noexcept
    {
      _data = krys::move(other._data);
      return *this;
    }

    // MARK: Construction/Assignment from `Keywords...`

    PrimitiveNumericOrKeyword(ValidKeywordForList<Keywords> auto keyword) noexcept : _data {keyword}
    {
    }

    // MARK: Equality

    KRYS_NODISCARD bool operator==(const PrimitiveNumericOrKeyword &other) const noexcept
    {
      return _data == other._data;
    }

    KRYS_NODISCARD bool operator==(const ValidKeywordForList<Keywords> auto &other) const noexcept
    {
      return _data == other;
    }

    KRYS_NODISCARD bool operator==(const Raw &other) const noexcept
    {
      return _data == other;
    }

    template <typename T>
    requires NumericRaw<T> && NestedUnitEnumOf<typename T::UnitType, UnitType>
    KRYS_NODISCARD constexpr bool operator==(const T &other) const noexcept
    {
      return _data == other;
    }

    template <UnitType UnitValue>
    KRYS_NODISCARD bool operator==(const ValueLiteral<UnitValue> &other) const noexcept
    {
      return _data == other;
    }

    template <NestedUnitEnumOf<UnitType> E, E UnitValue>
    KRYS_NODISCARD bool operator==(const ValueLiteral<UnitValue> &other) const noexcept
    {
      return _data == other;
    }

    // MARK: Conditional Accessors

    KRYS_NODISCARD Maybe<Raw> GetRaw() const noexcept
    {
      return _data.GetRaw();
    }

    KRYS_NODISCARD Maybe<Calc> GetCalc() const noexcept
    {
      return _data.GetCalc();
    }

    // MARK: Variant-Like Conformance

    template <typename T>
    KRYS_NODISCARD bool HoldsAlternative() const noexcept
    {
      if constexpr (SameType<T, NumericType>)
      {
        return IsCalc() || IsRaw();
      }
      else if constexpr (SameType<T, Calc>)
      {
        return IsCalc();
      }
      else if constexpr (SameType<T, Raw>)
      {
        return IsRaw();
      }
      else if constexpr (ValidKeywordForList<T, Keywords>)
      {
        return IsKeyword<T>();
      }
    }

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return _data.Visit(krys::CreateVisitor(std::forward<F>(f)...));
    }

    KRYS_NODISCARD bool IsKnownZero() const noexcept
    {
      return IsRaw() && _data._payload.Number == 0;
    }

    KRYS_NODISCARD bool IsKnownNotZero() const noexcept
    {
      return IsRaw() && _data._payload.Number != 0;
    }

    KRYS_NODISCARD bool IsRaw() const noexcept
    {
      return _data.IsRaw();
    }

    KRYS_NODISCARD bool IsCalc() const noexcept
    {
      return _data.IsCalc();
    }

    template <ValidKeywordForList<Keywords> Keyword>
    KRYS_NODISCARD bool IsKeyword() const noexcept
    {
      return _data.IsKeyword(Keyword {});
    }

    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      return _data.IsEmpty();
    }

  private:
    PrimitiveNumericOrKeyword(PrimitiveDataEmptyToken token) noexcept : _data {token}
    {
    }

    KRYS_NODISCARD Raw AsRaw() const noexcept
    {
      return _data.AsRaw();
    }

    KRYS_NODISCARD Calc AsCalc() const noexcept
    {
      return _data.AsCalc();
    }
  };
}

namespace krys::web::css
{
  template <typename N, typename... Ks>
  constexpr inline auto TreatAsVariantLike<css::specified::PrimitiveNumericOrKeyword<N, Ks...>> = true;
}

namespace krys
{
  template <typename N, typename... Ks>
  struct MarkableTraits<krys::web::css::specified::PrimitiveNumericOrKeyword<N, Ks...>>
  {
    KRYS_NODISCARD static bool
      IsEmptyValue(const krys::web::css::specified::PrimitiveNumericOrKeyword<N, Ks...> &value) noexcept
    {
      return value.IsEmpty();
    }

    KRYS_NODISCARD static krys::web::css::specified::PrimitiveNumericOrKeyword<N, Ks...> EmptyValue() noexcept
    {
      return krys::web::css::specified::PrimitiveNumericOrKeyword<N, Ks...> {
        krys::web::css::specified::PrimitiveDataEmptyToken {}};
    }
  };
}

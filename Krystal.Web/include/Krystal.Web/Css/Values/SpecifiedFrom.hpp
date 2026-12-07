#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Modules/Values/Units.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css
{
  namespace detail
  {
    /// @brief The @p T a primitive value is, if it is one. Types primitive values can't be never are.
    template <typename T>
    struct SpecifiedFromPrimitive
    {
      KRYS_NODISCARD Maybe<T> operator()(const PrimitiveValue &) const noexcept
      {
        return null;
      }
    };

    template <ValueId C>
    struct SpecifiedFromPrimitive<KeywordValueConstant<C>>
    {
      KRYS_NODISCARD Maybe<KeywordValueConstant<C>> operator()(const PrimitiveValue &value) const noexcept
      {
        return value.ValueId() == C ? Maybe<KeywordValueConstant<C>> {KeywordValueConstant<C> {}} : null;
      }
    };

    template <>
    struct SpecifiedFromPrimitive<CSSOMStringAtom>
    {
      KRYS_NODISCARD Maybe<CSSOMStringAtom> operator()(const PrimitiveValue &value) const noexcept
      {
        return value.IsString() ? Maybe<CSSOMStringAtom> {CSSOMStringAtom {value.StringValue()}} : null;
      }
    };

    template <specified::Numeric T>
    struct SpecifiedFromPrimitive<T>
    {
      KRYS_NODISCARD Maybe<T> operator()(const PrimitiveValue &value) const noexcept
      {
        using Unit = typename T::UnitType;
        auto unit = ToUnit<Unit>(value.Unit());
        if constexpr (SameType<Unit, NumberUnit> || SameType<Unit, IntegerUnit>)
        {
          if (value.IsNumberOrInteger())
          {
            unit = static_cast<Unit>(0);
          }
        }

        if (const auto *calc = value.CalcValue())
        {
          bool isMix = SameType<Unit, LengthPercentageUnit> && value.IsCalcPercentageWithLength();
          if (!unit && !isMix)
          {
            return null;
          }
          // Calc values don't change once built.
          return T {typename T::Calc {const_cast<specified::calc::Value &>(*calc)}};
        }

        if (!unit)
        {
          return null;
        }
        return T {typename T::Raw {*unit, value.template ResolveWithoutConversionData<double>()}};
      }
    };

    template <typename N, typename... Ks>
    struct SpecifiedFromPrimitive<specified::PrimitiveNumericOrKeyword<N, Ks...>>
    {
      using T = specified::PrimitiveNumericOrKeyword<N, Ks...>;

      KRYS_NODISCARD Maybe<T> operator()(const PrimitiveValue &value) const noexcept
      {
        if (value.IsValueId())
        {
          Maybe<T> result;
          (void)((value.ValueId() == Ks::Value && (result.emplace(Ks {}), true)) || ...);
          return result;
        }
        if (auto number = SpecifiedFromPrimitive<N> {}(value))
        {
          return T {krys::move(*number)};
        }
        return null;
      }
    };

    template <typename... Ts>
    struct SpecifiedFromPrimitive<Variant<Ts...>>
    {
      KRYS_NODISCARD Maybe<Variant<Ts...>> operator()(const PrimitiveValue &value) const noexcept
      {
        Maybe<Variant<Ts...>> result;
        auto tryAs = [&]<typename T>(std::type_identity<T>)
        {
          if (auto alternative = SpecifiedFromPrimitive<T> {}(value))
          {
            result.emplace(krys::move(*alternative));
            return true;
          }
          return false;
        };

        (void)(tryAs(std::type_identity<Ts> {}) || ...);
        return result;
      }
    };

    template <Range NumberRange, Range PercentageRange, typename V>
    struct SpecifiedFromPrimitive<
      specified::NumberOrPercentageResolvedToNumber<NumberRange, PercentageRange, V>>
    {
      using T = specified::NumberOrPercentageResolvedToNumber<NumberRange, PercentageRange, V>;

      KRYS_NODISCARD Maybe<T> operator()(const PrimitiveValue &value) const noexcept
      {
        auto number = SpecifiedFromPrimitive<Variant<typename T::Number, typename T::Percentage>> {}(value);
        return number ? Maybe<T> {T {krys::move(*number)}} : null;
      }
    };
  }

  /// @brief The specified value of type @p T that @p value holds, or null if it isn't one.
  // FIXME: Presentational hints, editing and computed values still make primitive values; remove this and
  // read the typed value once they don't.
  template <typename T>
  KRYS_NODISCARD Maybe<T> SpecifiedFrom(const Value &value) noexcept
  {
    if (const auto *typed = DynamicDowncast<TypedValue<T>>(value))
    {
      return typed->Get();
    }
    if (const auto *primitive = DynamicDowncast<PrimitiveValue>(value))
    {
      return detail::SpecifiedFromPrimitive<T> {}(*primitive);
    }
    return null;
  }
}

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/CSSOM/ValueNumber.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Concepts.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::specified::calc
{
  class Value;
}

namespace krys::web::css
{
  namespace detail
  {
    KRYS_NODISCARD ValueNumber CalcNumber(const specified::calc::Value &calc) noexcept;
  }

  /// @brief The number or calc() @p value is (through variants); otherwise null.
  template <typename T>
  KRYS_NODISCARD Maybe<ValueNumber> TypedNumber(const T &value) noexcept
  {
    if constexpr (IsNumericLiteral<T>)
    {
      return ValueNumber {.Value = static_cast<double>(value.Value), .Unit = ToUnitType(value.Unit)};
    }
    else if constexpr (specified::Calc<T>)
    {
      return detail::CalcNumber(value.Calc());
    }
    else if constexpr (VariantLike<T>)
    {
      return krys::SwitchOn(value, [](const auto &alternative) -> Maybe<ValueNumber>
                            { return TypedNumber(alternative); });
    }
    else if constexpr (ItemList<T>)
    {
      return value.size() == 1uz ? TypedNumber(value[0]) : null;
    }
    else
    {
      return null;
    }
  }
}

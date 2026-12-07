#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Modules/Values/UnitType.hpp"

namespace krys::web::css::specified::calc
{
  class Value;
}

namespace krys::web::css
{
  /// @brief The number a value is: one with a unit as written, or a `calc()`.
  struct ValueNumber
  {
    /// @brief The number written; 0 for a `calc()`.
    double Value {0.0};
    /// @brief The unit written, or the canonical unit of what the `calc()` resolves to (`px` for a length);
    /// `UnitType::Unknown` for a `calc()` mixing a percentage with another quantity.
    UnitType Unit {UnitType::Unknown};
    /// @brief The `calc()`, which the value it's from owns, or null.
    const specified::calc::Value *Calc {nullptr};
  };
}

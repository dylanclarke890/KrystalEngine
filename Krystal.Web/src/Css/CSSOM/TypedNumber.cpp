#include "Krystal.Web/Css/CSSOM/TypedNumber.hpp"
#include "Krystal.Web/Css/Values/Specified/Calc/Value.hpp"

namespace krys::web::css::detail
{
  ValueNumber CalcNumber(const specified::calc::Value &calc) noexcept
  {
    return {.Unit = calc.PrimitiveType(), .Calc = &calc};
  }
}

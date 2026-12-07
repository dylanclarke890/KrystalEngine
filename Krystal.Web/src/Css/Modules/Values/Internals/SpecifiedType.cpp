#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/Value.hpp"

namespace krys::web::css::detail
{
  ValueNumber CalcNumber(const specified::calc::Value &calc) noexcept
  {
    return {.Unit = calc.PrimitiveType(), .Calc = &calc};
  }
}

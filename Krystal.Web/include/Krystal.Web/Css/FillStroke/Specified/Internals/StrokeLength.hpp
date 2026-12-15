#pragma once

#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumericVariant.hpp"

namespace krys::web::css::specified
{
  /// @brief `<length-percentage> | <number>` in range @p R, where a number is in pixels.
  template <NumericRange R>
  using StrokeLength = NumericVariant<LengthPercentage<R>, Number<R>>;
}

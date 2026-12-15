#pragma once

#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'widows'> = <integer [1,∞]>
  /// @see https://drafts.csswg.org/css-break-4/#propdef-widows
  using Widows = Integer<Positive>;
}

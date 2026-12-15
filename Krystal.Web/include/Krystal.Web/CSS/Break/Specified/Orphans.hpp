#pragma once

#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'orphans'> = <integer [1,∞]>
  /// @see https://drafts.csswg.org/css-break-4/#propdef-orphans
  using Orphans = Integer<Positive>;
}

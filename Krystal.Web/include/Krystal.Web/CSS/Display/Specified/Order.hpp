#pragma once

#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'order'> = <integer>
  /// @see https://drafts.csswg.org/css-display-4/#propdef-order
  using Order = Integer<>;
}

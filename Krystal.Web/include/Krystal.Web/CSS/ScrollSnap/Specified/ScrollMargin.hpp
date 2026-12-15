#pragma once

#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'scroll-margin-*'> = <length>
  /// @see https://drafts.csswg.org/css-scroll-snap-1/#margin-longhands-physical
  using ScrollMarginEdge = Length<>;
}

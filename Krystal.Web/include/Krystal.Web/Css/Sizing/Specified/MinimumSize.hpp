#pragma once

#include "Krystal.Web/Css/Sizing/Specified/PreferredSize.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'min-width'> = auto | <box-size>
  /// @see https://drafts.csswg.org/css-sizing-3/#propdef-min-width
  using MinimumSize = PreferredSize;
}

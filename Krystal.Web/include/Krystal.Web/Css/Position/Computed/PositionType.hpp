#pragma once

#include "Krystal.Web/Css/Position/Generic/PositionType.hpp"

namespace krys::web::css::computed
{
  // <'position'> = static | relative | absolute | sticky | fixed
  // https://drafts.csswg.org/css-position-3/#propdef-position
  using PositionType = css::PositionType;
}

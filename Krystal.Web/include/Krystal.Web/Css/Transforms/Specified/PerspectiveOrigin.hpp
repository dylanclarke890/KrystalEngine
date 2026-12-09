#pragma once

#include "Krystal.Web/Css/Values/Specified/Position.hpp"

namespace krys::web::css::specified
{
  // <'perspective-origin'> = <position>
  // https://www.w3.org/TR/css-transforms-2/#propdef-perspective-origin
  using PerspectiveOrigin = Position;
  using PerspectiveOriginX = PositionX;
  using PerspectiveOriginY = PositionY;
}

#pragma once

#include "Krystal.Web/CSS/Motion/Specified/Types/RayFunction.hpp"
#include "Krystal.Web/CSS/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Specified/Url.hpp"

namespace krys::web::css::specified
{
  /// @grammar <offset-path> = <ray()> | <url> | <basic-shape>
  /// @see https://drafts.csswg.org/motion-1/#typedef-offset-path
  struct OffsetPathShape : OneOf<RayFunction, Url, BasicShape>
  {
    using OneOf::OneOf;
  };
}

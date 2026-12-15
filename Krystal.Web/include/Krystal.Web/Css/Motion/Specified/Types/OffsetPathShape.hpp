#pragma once

#include "Krystal.Web/Css/Motion/Specified/Types/RayFunction.hpp"
#include "Krystal.Web/Css/Shapes/Specified/BasicShape.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"

namespace krys::web::css::specified
{
  /// @grammar <offset-path> = <ray()> | <url> | <basic-shape>
  /// @see https://drafts.csswg.org/motion-1/#typedef-offset-path
  struct OffsetPathShape : OneOf<RayFunction, Url, BasicShape>
  {
    using OneOf::OneOf;
  };
}

#pragma once

#include "Krystal.Web/CSS/Motion/Specified/Types/OffsetRotateModifier.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'offset-rotate'> = [ auto | reverse ] || <angle>
  /// @see https://drafts.csswg.org/motion-1/#propdef-offset-rotate
  struct OffsetRotate : AnyOf<OffsetRotateModifier, Angle<>>
  {
    using AnyOf::AnyOf;
  };
}

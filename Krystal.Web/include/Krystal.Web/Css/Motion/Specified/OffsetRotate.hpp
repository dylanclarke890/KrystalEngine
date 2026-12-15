#pragma once

#include "Krystal.Web/Css/Motion/Specified/Types/OffsetRotateModifier.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'offset-rotate'> = [ auto | reverse ] || <angle>
  /// @see https://drafts.csswg.org/motion-1/#propdef-offset-rotate
  struct OffsetRotate : AnyOf<OffsetRotateModifier, Angle<>>
  {
    using AnyOf::AnyOf;
  };
}

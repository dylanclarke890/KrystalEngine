#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Types/TransformFunction.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  /// @grammar <transform-list> = <transform-function>+
  /// @see https://drafts.csswg.org/css-transforms-1/#typedef-transform-list
  using TransformList = SpaceSeparated<SmallList<TransformFunction, 0>>;
}

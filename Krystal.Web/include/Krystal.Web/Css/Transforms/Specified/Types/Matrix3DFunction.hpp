#pragma once

#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // matrix3d( <number>#{16} )
  struct Matrix3DFunction : Function<keywords::Matrix3d, CommaSeparated<Array<Number<>, 16>>>
  {
  };
}

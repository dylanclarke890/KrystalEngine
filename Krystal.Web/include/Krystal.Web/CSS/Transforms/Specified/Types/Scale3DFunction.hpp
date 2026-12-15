#pragma once

#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/ScaleFactor.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  // scale3d( [ <number> | <percentage> ]#{3} )
  struct Scale3DFunction : Function<keywords::Scale3d, CommaSeparated<Array<ScaleFactor, 3>>>
  {
  };
}

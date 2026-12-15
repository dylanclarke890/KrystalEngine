#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/Css/Transforms/Specified/Types/ScaleFactor.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  // scale( [ <number> | <percentage> ]#{1,2} )
  struct ScaleFunction : Function<keywords::Scale, CommaSeparated<Tuple<ScaleFactor, Maybe<ScaleFactor>>>>
  {
  };
}

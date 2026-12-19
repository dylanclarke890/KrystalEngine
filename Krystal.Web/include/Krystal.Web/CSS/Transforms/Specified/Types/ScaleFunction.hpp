#pragma once

#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/ScaleFactor.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  // scale( [ <number> | <percentage> ]#{1,2} )
  struct ScaleFunction
      : Function<keywords::Scale, CommaSeparated<AggregateTuple<ScaleFactor, Maybe<ScaleFactor>>>>
  {
  };
}

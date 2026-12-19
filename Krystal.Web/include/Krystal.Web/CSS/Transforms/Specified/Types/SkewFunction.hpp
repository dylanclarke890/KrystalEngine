#pragma once

#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // skew( [ <angle> | <zero> ] , [ <angle> | <zero> ]? )
  struct SkewFunction : Function<keywords::Skew, CommaSeparated<AggregateTuple<Angle<>, Maybe<Angle<>>>>>
  {
  };
}

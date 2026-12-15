#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // skew( [ <angle> | <zero> ] , [ <angle> | <zero> ]? )
  struct SkewFunction : Function<keywords::Skew, CommaSeparated<Tuple<Angle<>, Maybe<Angle<>>>>>
  {
  };
}

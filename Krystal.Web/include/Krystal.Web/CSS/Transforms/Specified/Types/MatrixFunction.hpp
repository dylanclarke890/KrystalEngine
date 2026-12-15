#pragma once

#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // matrix( <number>#{6} )
  struct MatrixFunction : Function<keywords::Matrix, CommaSeparated<Array<Number<>, 6>>>
  {
  };
}

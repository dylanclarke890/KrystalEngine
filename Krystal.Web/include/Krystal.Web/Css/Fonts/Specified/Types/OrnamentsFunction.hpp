#pragma once

#include "Krystal.Web/Css/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  struct OrnamentsFunction : Function<keywords::Ornaments, CustomIdentifier>
  {
  };
}

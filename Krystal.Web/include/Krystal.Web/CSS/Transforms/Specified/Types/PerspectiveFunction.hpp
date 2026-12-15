#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // perspective( [ <length [0,∞]> | none ] )
  struct PerspectiveFunction : Function<keywords::Perspective, Variant<Length<NonNegative>, keywords::None>>
  {
  };
}

#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifier.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  struct CharacterVariantFunction
      : Function<keywords::CharacterVariant, CommaSeparated<SmallList<CustomIdentifier, 0>>>
  {
  };
}

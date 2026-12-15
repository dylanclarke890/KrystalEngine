#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Lists/Specified/Types/CounterDirective.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief What `counter-reset`, `counter-increment` and `counter-set` take.
  // none | [ <counter-name> <integer>? ]+
  struct CounterDirectives : OneOf<keywords::None, SpaceSeparated<SmallList<CounterDirective, 0>>>
  {
    using OneOf::OneOf;
  };
}

#pragma once

#include "Krystal.Web/CSS/Values/Identifiers/CustomIdentifierExcluding.hpp"

namespace krys::web::css::specified
{
  /// @grammar <counter-name> = <custom-ident>, other than `none`
  /// @see https://drafts.csswg.org/css-lists-3/#typedef-counter-name
  using CounterName = CustomIdentifierExcluding<keywords::None>;
}

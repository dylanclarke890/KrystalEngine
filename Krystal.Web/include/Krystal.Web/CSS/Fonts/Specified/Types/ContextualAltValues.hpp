#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <contextual-alt-values> = [ contextual | no-contextual ]
  struct ContextualAltValues : OneOf<keywords::Contextual, keywords::NoContextual>
  {
    using OneOf::OneOf;
  };
}

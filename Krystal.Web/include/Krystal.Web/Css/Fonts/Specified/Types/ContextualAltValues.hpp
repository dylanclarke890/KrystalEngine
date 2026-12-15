#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <contextual-alt-values> = [ contextual | no-contextual ]
  struct ContextualAltValues : OneOf<keywords::Contextual, keywords::NoContextual>
  {
    using OneOf::OneOf;
  };
}

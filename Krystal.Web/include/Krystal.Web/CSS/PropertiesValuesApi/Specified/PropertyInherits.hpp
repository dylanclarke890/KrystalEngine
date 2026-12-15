#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'inherits'> = true | false
  /// @see https://drafts.css-houdini.org/css-properties-values-api-1/#descdef-property-inherits
  struct PropertyInherits : OneOf<keywords::True, keywords::False>
  {
    using OneOf::OneOf;
  };
}

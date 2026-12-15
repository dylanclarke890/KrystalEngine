#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief Whether the user can drag an element.
  /// @grammar <'-internal-user-drag'> = auto | none | element
  struct UserDrag : OneOf<keywords::Auto, keywords::None, keywords::Element>
  {
    using OneOf::OneOf;
  };
}

#pragma once

#include "Krystal.Web/Css/Values/Identifiers/CustomIdentifierExcluding.hpp"

namespace krys::web::css::specified
{
  /// @brief A grid line's name: a `<custom-ident>` other than `span` and `auto`.
  /// @see https://drafts.csswg.org/css-grid-2/#grid-placement-slot
  using GridLineName = CustomIdentifierExcluding<keywords::Auto, keywords::Span>;
}

#pragma once

#include "Krystal.Web/Css/AnchorPosition/Specified/Types/TrySize.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief The order the position options are tried in.
  /// @grammar <'position-try-order'> = normal | <try-size>
  /// @see https://drafts.csswg.org/css-anchor-position-1/#propdef-position-try-order
  struct PositionTryOrder : OneOf<keywords::Normal, TrySize>
  {
    using OneOf::OneOf;
  };
}

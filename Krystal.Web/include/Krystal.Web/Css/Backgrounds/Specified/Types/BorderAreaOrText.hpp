#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `border-area`, `text`, or both.
  /// @grammar border-area || text
  /// @see https://drafts.csswg.org/css-backgrounds-4/#typedef-bg-clip
  struct BorderAreaOrText : AnyOf<keywords::BorderArea, keywords::Text>
  {
    using AnyOf::AnyOf;
  };
}

#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief The position that can go with `legacy` in `justify-items`.
  /// @grammar left | right | center
  /// @see https://drafts.csswg.org/css-align/#valdef-justify-items-legacy
  struct LegacyPosition : OneOf<keywords::Left, keywords::Right, keywords::Center>
  {
    using OneOf::OneOf;
  };
}

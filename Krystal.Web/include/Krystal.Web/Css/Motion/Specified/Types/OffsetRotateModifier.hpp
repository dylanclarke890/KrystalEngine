#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief Whether the element follows the path's direction, or its reverse.
  /// @grammar [ auto | reverse ]
  /// @see https://drafts.csswg.org/motion-1/#propdef-offset-rotate
  struct OffsetRotateModifier : OneOf<keywords::Auto, keywords::Reverse>
  {
    using OneOf::OneOf;
  };
}

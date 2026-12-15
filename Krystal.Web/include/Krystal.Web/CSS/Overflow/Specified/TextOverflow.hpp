#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-overflow'> = clip | ellipsis
  /// @see https://drafts.csswg.org/css-overflow-3/#propdef-text-overflow
  // FIXME: Take css-overflow-4's `[ clip | ellipsis | <string> | fade | <fade()> ]{1,2}`.
  struct TextOverflow : OneOf<keywords::Clip, keywords::Ellipsis>
  {
    using OneOf::OneOf;
  };
}

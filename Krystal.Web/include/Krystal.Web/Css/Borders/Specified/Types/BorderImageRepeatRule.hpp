#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief How the image's sides and middle are fitted to one axis.
  /// @grammar stretch | repeat | round | space
  /// @see https://drafts.csswg.org/css-borders-4/#propdef-border-image-repeat
  struct BorderImageRepeatRule : OneOf<keywords::Stretch, keywords::Repeat, keywords::Round, keywords::Space>
  {
    using OneOf::OneOf;
  };
}

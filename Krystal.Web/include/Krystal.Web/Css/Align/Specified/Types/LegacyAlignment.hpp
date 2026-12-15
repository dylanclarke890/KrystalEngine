#pragma once

#include "Krystal.Web/Css/Align/Specified/Types/LegacyPosition.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AllOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `justify-items` with the position its descendants inherit.
  /// @grammar legacy && [ left | right | center ]
  /// @see https://drafts.csswg.org/css-align/#valdef-justify-items-legacy
  struct LegacyAlignment : AllOf<keywords::Legacy, LegacyPosition>
  {
    using AllOf::AllOf;
  };
}

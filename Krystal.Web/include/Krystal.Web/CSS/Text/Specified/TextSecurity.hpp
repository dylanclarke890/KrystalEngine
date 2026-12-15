#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief Whether text is drawn as discs, as in password fields.
  /// @grammar <'-internal-text-security'> = none | disc
  struct TextSecurity : OneOf<keywords::None, keywords::Disc>
  {
    using OneOf::OneOf;
  };
}

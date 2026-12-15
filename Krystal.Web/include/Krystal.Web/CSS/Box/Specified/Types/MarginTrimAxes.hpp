#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief The axes whose margins are trimmed.
  /// @grammar block || inline
  /// @see https://drafts.csswg.org/css-box-4/#propdef-margin-trim
  struct MarginTrimAxes : AnyOf<keywords::Block, keywords::Inline>
  {
    using AnyOf::AnyOf;
  };
}

#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief The sides whose margins are trimmed.
  /// @grammar block-start || inline-start || block-end || inline-end
  /// @see https://drafts.csswg.org/css-box-4/#propdef-margin-trim
  struct MarginTrimSides
      : AnyOf<keywords::BlockStart, keywords::InlineStart, keywords::BlockEnd, keywords::InlineEnd>
  {
    using AnyOf::AnyOf;
  };
}

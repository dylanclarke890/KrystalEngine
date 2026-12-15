#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/Types/PositionTryFallback.hpp"
#include "Krystal.Web/CSS/Values/Generic/ListOrNone.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  /// @brief The position options to try when the box overflows its containing block.
  /// @grammar <'position-try-fallbacks'> = none | [ [ <dashed-ident> || <try-tactic> ] | <position-area> ]#
  /// @see https://drafts.csswg.org/css-anchor-position-1/#propdef-position-try-fallbacks
  struct PositionTryFallbacks : ListOrNone<CommaSeparated<SmallList<PositionTryFallback, 0>>>
  {
    using ListOrNone::ListOrNone;
  };
}

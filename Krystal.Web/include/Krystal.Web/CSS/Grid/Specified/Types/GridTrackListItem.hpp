#pragma once

#include "Krystal.Web/CSS/Grid/Specified/Types/GridLineNames.hpp"
#include "Krystal.Web/CSS/Grid/Specified/Types/GridRepeatFunction.hpp"
#include "Krystal.Web/CSS/Grid/Specified/Types/GridTrackSize.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <line-names> | <track-size> | repeat()
  /// @see https://drafts.csswg.org/css-grid-2/#typedef-track-list
  struct GridTrackListItem : OneOf<GridTrackSize, GridLineNames, GridRepeatFunction>
  {
    using OneOf::OneOf;
  };
}

#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Grid/Specified/Types/GridRepeatCount.hpp"
#include "Krystal.Web/CSS/Grid/Specified/Types/GridRepeatItem.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"
#include "Krystal.Web/CSS/Values/Specified/Pair.hpp"

namespace krys::web::css::specified
{
  // repeat( [ <integer [1,∞]> | auto-fill | auto-fit ] , [ <line-names>? <track-size> ]+ <line-names>? ), or
  // only line names in a subgrid.
  /// @see https://drafts.csswg.org/css-grid-2/#funcdef-repeat
  struct GridRepeatFunction
      : Function<keywords::Repeat,
                 CommaSeparated<Pair<GridRepeatCount, SpaceSeparated<SmallList<GridRepeatItem, 0>>>>>
  {
  };
}

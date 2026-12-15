#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Grid/Specified/Types/GridTrackListItem.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  /// @grammar <track-list> | <auto-track-list>
  /// @see https://drafts.csswg.org/css-grid-2/#typedef-track-list
  using GridTrackList = SpaceSeparated<SmallList<GridTrackListItem, 0>>;
}

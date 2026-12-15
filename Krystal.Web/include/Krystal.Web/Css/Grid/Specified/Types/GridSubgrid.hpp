#pragma once

#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/Css/Grid/Specified/Types/GridTrackList.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  /// @brief `subgrid` and its lines' names; without any, it's the keyword alone.
  using GridSubgrid = SpaceSeparated<Tuple<keywords::Subgrid, GridTrackList>>;
}

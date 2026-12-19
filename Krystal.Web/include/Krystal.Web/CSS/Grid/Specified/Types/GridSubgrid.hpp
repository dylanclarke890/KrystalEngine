#pragma once

#include "Krystal.Core/Types/AggregateTuple.hpp"
#include "Krystal.Core/Types/Tuple.hpp"
#include "Krystal.Web/CSS/Grid/Specified/Types/GridTrackList.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  /// @brief `subgrid` and its lines' names; without any, it's the keyword alone.
  using GridSubgrid = SpaceSeparated<AggregateTuple<keywords::Subgrid, GridTrackList>>;
}

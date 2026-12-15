#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Grid/Specified/Types/GridTrackSize.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief `grid-auto-columns`' and `grid-auto-rows`' value.
  /// @grammar <track-size>+
  /// @see https://drafts.csswg.org/css-grid-2/#propdef-grid-auto-columns
  using GridTrackSizes = SpaceSeparated<SmallList<GridTrackSize, 0>>;
}

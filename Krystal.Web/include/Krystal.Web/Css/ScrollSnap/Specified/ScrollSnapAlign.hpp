#pragma once

#include "Krystal.Web/Css/ScrollSnap/Specified/Types/ScrollSnapAxisAlign.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Pair.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'scroll-snap-align'> = [ none | start | end | center ]{1,2}
  /// @see https://drafts.csswg.org/css-scroll-snap-1/#propdef-scroll-snap-align
  /// @brief The block axis's alignment, then the inline axis's (the block axis's when left out).
  using ScrollSnapAlign = SpaceSeparated<Coalescing<Pair<ScrollSnapAxisAlign>>>;
}

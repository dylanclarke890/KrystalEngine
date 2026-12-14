#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Pair.hpp"

namespace krys::web::css::specified
{
  // [ none | start | end | center ]
  struct ScrollSnapAxisAlign : OneOf<keywords::None, keywords::Start, keywords::End, keywords::Center>
  {
    using OneOf::OneOf;
  };

  // <'scroll-snap-align'> = [ none | start | end | center ]{1,2}
  // https://drafts.csswg.org/css-scroll-snap-1/#propdef-scroll-snap-align
  /// @brief The block axis's alignment, then the inline axis's (the block axis's when left out).
  using ScrollSnapAlign = SpaceSeparated<Coalescing<Pair<ScrollSnapAxisAlign>>>;
}

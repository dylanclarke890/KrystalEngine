#pragma once

#include "Krystal.Web/CSS/ScrollSnap/Specified/Types/ScrollSnapTypeAxis.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'scroll-snap-type'> = none | [ x | y | block | inline | both ] [ mandatory | proximity ]?
  /// @see https://drafts.csswg.org/css-scroll-snap-1/#propdef-scroll-snap-type
  // FIXME: Take the draft's `pair` axis; and support css-scroll-snap-2's scroll-initial-target,
  // `none | nearest`.
  struct ScrollSnapType : OneOf<keywords::None, ScrollSnapTypeAxis>
  {
    using OneOf::OneOf;
  };
}

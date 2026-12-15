#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief One axis's alignment in `scroll-snap-align`.
  /// @grammar [ none | start | end | center ]
  /// @see https://drafts.csswg.org/css-scroll-snap-1/#propdef-scroll-snap-align
  struct ScrollSnapAxisAlign : OneOf<keywords::None, keywords::Start, keywords::End, keywords::Center>
  {
    using OneOf::OneOf;
  };
}

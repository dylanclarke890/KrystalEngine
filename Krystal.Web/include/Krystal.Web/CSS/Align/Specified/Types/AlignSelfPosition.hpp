#pragma once

#include "Krystal.Web/CSS/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/CSS/Align/Specified/Types/SelfPosition.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `align-self`'s position, with what to do if the box overflows its container.
  // <overflow-position>? [ normal | <self-position> ]
  struct AlignSelfPosition : PositionalAlignment<OneOf<keywords::Normal, SelfPosition>>
  {
    using PositionalAlignment::PositionalAlignment;
  };
}

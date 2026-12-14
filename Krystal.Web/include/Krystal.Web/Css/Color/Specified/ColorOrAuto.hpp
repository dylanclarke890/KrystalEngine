#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // auto | <color>
  /// @brief `accent-color`'s and `caret-color`'s value.
  struct ColorOrAuto : OneOf<keywords::Auto, Color>
  {
    using OneOf::OneOf;
  };
}

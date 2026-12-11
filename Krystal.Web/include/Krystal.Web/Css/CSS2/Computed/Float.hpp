#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/CSS2/Generic/Float.hpp"

namespace krys::web::css::computed
{
  /// @brief The used value of `float`: `inline-start` and `inline-end` resolved to a side.
  enum class UsedFloat : uint8
  {
    None = 1 << 0,
    Left = 1 << 1,
    Right = 1 << 2,
  };

  // <'float'> = none | left | right | inline-start | inline-end
  // https://www.w3.org/TR/CSS22/visuren.html#float-position
  using Float = css::Float;
}

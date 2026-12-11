#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/CSS2/Generic/Clear.hpp"

namespace krys::web::css::computed
{
  /// @brief The used value of `clear`: `inline-start` and `inline-end` resolved to a side.
  enum class UsedClear : uint8
  {
    None,
    Left,
    Right,
    Both,
  };

  // <'clear'> = none | left | right | inline-start | inline-end | both
  // https://www.w3.org/TR/CSS22/visuren.html#propdef-clear
  using Clear = css::Clear;
}

#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/CSS2/Generic/Clear.hpp"

namespace krys::web::css::computed
{
  // <'clear'> = none | left | right | inline-start | inline-end | both
  // https://www.w3.org/TR/CSS22/visuren.html#propdef-clear
  using Clear = css::Clear;
}

#pragma once

#include "Krystal.Web/Css/Inline/Generic/DominantBaseline.hpp"

namespace krys::web::css::specified
{
  // <'dominant-baseline'> = auto | text-bottom | alphabetic | ideographic | middle | central | mathematical |
  // hanging | text-top
  // https://drafts.csswg.org/css-inline-3/#propdef-dominant-baseline
  using DominantBaseline = css::DominantBaseline;
}

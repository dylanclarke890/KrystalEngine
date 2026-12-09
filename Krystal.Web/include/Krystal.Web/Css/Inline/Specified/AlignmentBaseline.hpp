#pragma once

#include "Krystal.Web/Css/Inline/Generic/AlignmentBaseline.hpp"

namespace krys::web::css::specified
{
  // <'alignment-baseline'> = baseline | text-bottom | alphabetic | ideographic | middle | central |
  // mathematical | hanging | text-top
  // https://drafts.csswg.org/css-inline-3/#propdef-alignment-baseline
  using AlignmentBaseline = css::AlignmentBaseline;
}

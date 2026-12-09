#pragma once

#include "Krystal.Web/Css/Break/Generic/BreakBetween.hpp"

namespace krys::web::css::specified
{
  // <'break-before'>/<'break-after'> = auto | avoid | always | all | avoid-page | page | left | right | recto
  // | verso | avoid-column | column | avoid-region | region
  // https://drafts.csswg.org/css-break-3/#propdef-break-before
  using BreakBetween = css::BreakBetween;
}

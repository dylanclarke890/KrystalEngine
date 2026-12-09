#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css
{
  // <'fill-rule'> = nonzero | evenodd
  // https://svgwg.org/svg2-draft/painting.html#FillRuleProperty
  using FillRule = Variant<keywords::Nonzero, keywords::Evenodd>;
}

#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // <'vertical-align'> = baseline | sub | super | top | text-top | middle | bottom | text-bottom |
  //                      <length-percentage>
  // https://drafts.csswg.org/css2/#propdef-vertical-align
  using VerticalAlign = NumericVariant<LengthPercentage<>, keywords::Baseline, keywords::Sub, keywords::Super,
                                       keywords::Top, keywords::TextTop, keywords::Middle, keywords::Bottom,
                                       keywords::TextBottom, keywords::InternalBaselineMiddle>;
}

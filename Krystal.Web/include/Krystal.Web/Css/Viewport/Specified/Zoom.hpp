#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // <'zoom'> = <percentage [0,∞]> | <number [0,∞]>
  // https://drafts.csswg.org/css-viewport/#propdef-zoom
  using Zoom = NumericVariant<Percentage<NonNegative>, Number<NonNegative>>;
}

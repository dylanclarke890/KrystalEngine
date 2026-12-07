#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // <'font-width'> = normal | <percentage [0,∞]> | ultra-condensed | extra-condensed | condensed |
  //                  semi-condensed | semi-expanded | expanded | extra-expanded | ultra-expanded
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-width
  using FontWidth =
    NumericVariant<keywords::Normal, keywords::UltraCondensed, keywords::ExtraCondensed, keywords::Condensed,
                   keywords::SemiCondensed, keywords::SemiExpanded, keywords::Expanded,
                   keywords::ExtraExpanded, keywords::UltraExpanded, Percentage<NonNegative>>;
}

namespace krys::web::css
{
  // Instantiated in FontWidth.cpp.
  extern template struct SpecifiedType<specified::FontWidth>;
}

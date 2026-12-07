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
  // <'font-size'> = <absolute-size> | <relative-size> | <length-percentage [0,∞]> | math
  /// @brief With the user agent's own `-internal-ruby-text`.
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-size
  using FontSize = NumericVariant<keywords::XxSmall, keywords::XSmall, keywords::Small, keywords::Medium,
                                  keywords::Large, keywords::XLarge, keywords::XxLarge, keywords::XxxLarge,
                                  keywords::Larger, keywords::Smaller, keywords::Math,
                                  keywords::InternalRubyText, LengthPercentage<NonNegative>>;
}

namespace krys::web::css
{
  // Instantiated in FontSize.cpp.
  extern template struct SpecifiedType<specified::FontSize>;
}

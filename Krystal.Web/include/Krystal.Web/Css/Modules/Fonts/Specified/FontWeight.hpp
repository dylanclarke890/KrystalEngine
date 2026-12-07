#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericVariant.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  using FontWeightNumber = Number<Range {1, 1'000}>;

  // <'font-weight'> = normal | bold | <number [1,1000]> | bolder | lighter
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-weight
  using FontWeight =
    NumericVariant<keywords::Normal, keywords::Bold, keywords::Bolder, keywords::Lighter, FontWeightNumber>;
}

namespace krys::web::css
{
  // Instantiated in FontWeight.cpp.
  extern template struct SpecifiedType<specified::FontWeight>;
}

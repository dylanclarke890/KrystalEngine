#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include <tuple>

namespace krys::web::css::specified
{
  // <'translate'> = none | <length-percentage> [ <length-percentage> <length>? ]?
  /// @brief In its shortest form: without trailing lengths known to be zero.
  // https://drafts.csswg.org/css-transforms-2/#propdef-translate
  using Translate = Variant<keywords::None, LengthPercentage<>,
                            SpaceSeparated<std::tuple<LengthPercentage<>, LengthPercentage<>>>,
                            SpaceSeparated<std::tuple<LengthPercentage<>, LengthPercentage<>, Length<>>>>;
}

namespace krys::web::css
{
  // Instantiated in Translate.cpp.
  extern template struct SpecifiedType<specified::Translate>;
}

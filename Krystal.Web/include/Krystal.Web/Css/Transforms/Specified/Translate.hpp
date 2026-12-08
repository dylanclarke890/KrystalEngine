#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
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

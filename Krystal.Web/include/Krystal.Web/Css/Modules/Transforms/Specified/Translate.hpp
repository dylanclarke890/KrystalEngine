#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"

namespace krys::web::css::specified
{
  // <'translate'> = none | <length-percentage> [ <length-percentage> <length>? ]?
  /// @brief In its shortest form: without trailing lengths known to be zero.
  // https://drafts.csswg.org/css-transforms-2/#propdef-translate
  using Translate =
    Variant<keywords::None, LengthPercentage<>, SpaceSeparatedTuple<LengthPercentage<>, LengthPercentage<>>,
            SpaceSeparatedTuple<LengthPercentage<>, LengthPercentage<>, Length<>>>;
}

namespace krys::web::css
{
  // Instantiated in Translate.cpp.
  extern template struct SpecifiedType<specified::Translate>;
}

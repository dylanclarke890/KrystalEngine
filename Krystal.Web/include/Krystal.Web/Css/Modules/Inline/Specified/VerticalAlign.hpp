#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"

namespace krys::web::css::specified
{
  // <'vertical-align'> = baseline | sub | super | top | text-top | middle | bottom | text-bottom |
  //                      <length-percentage>
  // https://drafts.csswg.org/css2/#propdef-vertical-align
  using VerticalAlign =
    PrimitiveNumericOrKeyword<LengthPercentage<>, keywords::Baseline, keywords::Sub, keywords::Super,
                              keywords::Top, keywords::TextTop, keywords::Middle, keywords::Bottom,
                              keywords::TextBottom, keywords::InternalBaselineMiddle>;
}

namespace krys::web::css
{
  // Instantiated in VerticalAlign.cpp.
  extern template struct SpecifiedType<specified::VerticalAlign>;
}

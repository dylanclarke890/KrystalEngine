#pragma once

#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // <'flex-basis'> = content | <'width'>
  // https://drafts.csswg.org/css-flexbox-1/#propdef-flex-basis
  using FlexBasis = PrimitiveNumericOrKeyword<LengthPercentage<NonNegativeUnzoomed>, keywords::Content,
                                              keywords::Auto, keywords::MinContent, keywords::MaxContent,
                                              keywords::FitContent, keywords::Stretch>;
}

namespace krys::web::css
{
  // Instantiated in FlexBasis.cpp.
  extern template struct SpecifiedType<specified::FlexBasis>;
}

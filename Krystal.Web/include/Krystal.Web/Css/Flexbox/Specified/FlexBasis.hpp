#pragma once

#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"
#include "Krystal.Web/Css/Values/Specified/PrimitiveNumeric.hpp"

namespace krys::web::css::specified
{
  // <'flex-basis'> = content | <'width'>
  // https://drafts.csswg.org/css-flexbox-1/#propdef-flex-basis
  using FlexBasis =
    NumericVariant<LengthPercentage<NonNegativeUnzoomed>, keywords::Content, keywords::Auto,
                   keywords::MinContent, keywords::MaxContent, keywords::FitContent, keywords::Stretch>;
}

namespace krys::web::css
{
  // Instantiated in FlexBasis.cpp.
  extern template struct SpecifiedType<specified::FlexBasis>;
}

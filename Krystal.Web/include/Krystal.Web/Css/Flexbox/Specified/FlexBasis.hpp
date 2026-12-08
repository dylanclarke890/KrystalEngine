#pragma once

#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // <'flex-basis'> = content | <'width'>
  // https://drafts.csswg.org/css-flexbox-1/#propdef-flex-basis
  using FlexBasis =
    NumericVariant<LengthPercentage<NonNegativeUnzoomed>, keywords::Content, keywords::Auto,
                   keywords::MinContent, keywords::MaxContent, keywords::FitContent, keywords::Stretch>;
}

#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'direction'> = ltr | rtl
  // https://www.w3.org/TR/css-writing-modes-3/#propdef-direction
  using Direction = Variant<keywords::Ltr, keywords::Rtl>;
}

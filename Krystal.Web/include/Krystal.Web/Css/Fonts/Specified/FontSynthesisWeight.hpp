#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'font-synthesis-weight'> = auto | none
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-synthesis-weight
  using FontSynthesisWeight = Variant<keywords::Auto, keywords::None>;
}

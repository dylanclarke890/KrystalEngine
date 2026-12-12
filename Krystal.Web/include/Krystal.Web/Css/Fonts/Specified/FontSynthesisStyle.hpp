#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'font-synthesis-style'> = auto | none
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-synthesis-style
  using FontSynthesisStyle = Variant<keywords::Auto, keywords::None>;
}

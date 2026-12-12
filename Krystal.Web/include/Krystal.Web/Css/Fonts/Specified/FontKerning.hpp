#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'font-kerning'> = auto | normal | none
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-kerning
  using FontKerning = Variant<keywords::Auto, keywords::Normal, keywords::None>;
}

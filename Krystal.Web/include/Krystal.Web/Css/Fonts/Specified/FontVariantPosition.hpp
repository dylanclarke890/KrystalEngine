#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'font-variant-position'> = normal | sub | super
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-variant-position
  using FontVariantPosition = Variant<keywords::Normal, keywords::Sub, keywords::Super>;
}

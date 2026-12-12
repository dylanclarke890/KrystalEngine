#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'clip-rule'> = nonzero | evenodd
  // https://drafts.csswg.org/css-masking-1/#propdef-clip-rule
  using ClipRule = Variant<keywords::Nonzero, keywords::Evenodd>;
}

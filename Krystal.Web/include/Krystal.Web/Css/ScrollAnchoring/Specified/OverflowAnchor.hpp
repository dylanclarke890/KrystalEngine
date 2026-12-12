#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'overflow-anchor'> = none | auto
  // https://www.w3.org/TR/css-scroll-anchoring-1/#propdef-overflow-anchor
  using OverflowAnchor = Variant<keywords::None, keywords::Auto>;
}

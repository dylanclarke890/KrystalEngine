#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'text-orientation'> = sideways | mixed | upright
  // https://drafts.csswg.org/css-writing-modes-3/#text-orientation
  using TextOrientation = Variant<keywords::Sideways, keywords::Mixed, keywords::Upright>;
}

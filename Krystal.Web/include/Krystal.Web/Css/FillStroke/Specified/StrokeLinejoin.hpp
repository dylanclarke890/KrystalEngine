#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'stroke-linejoin'> = miter | round | bevel
  // https://drafts.csswg.org/fill-stroke-3/#propdef-stroke-linejoin
  using StrokeLinejoin = Variant<keywords::Miter, keywords::Round, keywords::Bevel>;
}

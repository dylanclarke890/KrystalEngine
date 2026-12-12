#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'stroke-linecap'> = butt | round | square
  // https://drafts.csswg.org/fill-stroke-3/#propdef-stroke-linecap
  using StrokeLinecap = Variant<keywords::Butt, keywords::Round, keywords::Square>;
}

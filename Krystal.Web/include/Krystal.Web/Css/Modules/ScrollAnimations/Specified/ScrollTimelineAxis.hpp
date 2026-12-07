#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // <axis> = block | inline | x | y
  // https://drafts.csswg.org/scroll-animations-1/#typedef-axis
  using ScrollTimelineAxis = Variant<keywords::Block, keywords::Inline, keywords::X, keywords::Y>;
}

namespace krys::web::css
{
  // Instantiated in ScrollTimelineAxis.cpp.
  extern template class TypedValue<specified::ScrollTimelineAxis>;
}

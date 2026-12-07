#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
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
  template <>
  constexpr inline bool IsListItem<specified::ScrollTimelineAxis> = true;

  // Instantiated in ScrollTimelineAxis.cpp.
  extern template struct SpecifiedType<specified::ScrollTimelineAxis>;
  extern template struct SpecifiedType<CommaSeparatedList<specified::ScrollTimelineAxis>>;
}

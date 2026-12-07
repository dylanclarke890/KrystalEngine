#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // <transition-behavior-value> = normal | allow-discrete
  // https://drafts.csswg.org/css-transitions-2/#typedef-transition-behavior-value
  using TransitionBehavior = Variant<keywords::Normal, keywords::AllowDiscrete>;
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::TransitionBehavior> = true;

  // Instantiated in TransitionBehavior.cpp.
  extern template struct SpecifiedType<specified::TransitionBehavior>;
  extern template struct SpecifiedType<CommaSeparatedList<specified::TransitionBehavior>>;
}

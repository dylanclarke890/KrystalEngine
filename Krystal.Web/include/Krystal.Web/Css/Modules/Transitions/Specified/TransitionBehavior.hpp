#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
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
  extern template class TypedValue<specified::TransitionBehavior>;
  extern template class TypedValue<CommaSeparatedList<specified::TransitionBehavior>>;
}

#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/TypedValue.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // <single-animation-composition> = replace | add | accumulate
  // https://drafts.csswg.org/css-animations-2/#animation-composition
  using SingleAnimationComposition = Variant<keywords::Replace, keywords::Add, keywords::Accumulate>;

  // <single-animation-direction> = normal | reverse | alternate | alternate-reverse
  // https://drafts.csswg.org/css-animations-1/#typedef-single-animation-direction
  using SingleAnimationDirection =
    Variant<keywords::Normal, keywords::Reverse, keywords::Alternate, keywords::AlternateReverse>;

  // <single-animation-fill-mode> = none | forwards | backwards | both
  // https://drafts.csswg.org/css-animations-1/#typedef-single-animation-fill-mode
  using SingleAnimationFillMode =
    Variant<keywords::None, keywords::Forwards, keywords::Backwards, keywords::Both>;

  // <single-animation-play-state> = running | paused
  // https://drafts.csswg.org/css-animations-1/#typedef-single-animation-play-state
  using SingleAnimationPlayState = Variant<keywords::Running, keywords::Paused>;
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationComposition> = true;

  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationDirection> = true;

  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationFillMode> = true;

  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationPlayState> = true;

  // Instantiated in SingleAnimationKeywords.cpp.
  extern template class TypedValue<specified::SingleAnimationComposition>;
  extern template class TypedValue<CommaSeparatedList<specified::SingleAnimationComposition>>;
  extern template class TypedValue<specified::SingleAnimationDirection>;
  extern template class TypedValue<CommaSeparatedList<specified::SingleAnimationDirection>>;
  extern template class TypedValue<specified::SingleAnimationFillMode>;
  extern template class TypedValue<CommaSeparatedList<specified::SingleAnimationFillMode>>;
  extern template class TypedValue<specified::SingleAnimationPlayState>;
  extern template class TypedValue<CommaSeparatedList<specified::SingleAnimationPlayState>>;
}

#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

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
}

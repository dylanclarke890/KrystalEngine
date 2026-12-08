#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Range.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"

namespace krys::web::css::specified
{
  // <single-animation-duration> = auto | <time [0,∞]>
  // https://drafts.csswg.org/css-animations-2/#animation-duration
  using SingleAnimationDuration = NumericVariant<Time<NonNegative>, keywords::Auto>;

  // <single-animation-iteration-count> = infinite | <number [0,∞]>
  // https://drafts.csswg.org/css-animations-1/#typedef-single-animation-iteration-count
  using SingleAnimationIterationCount = NumericVariant<Number<NonNegative>, keywords::Infinite>;
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationDuration> = true;

  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationIterationCount> = true;

  // Instantiated in SingleAnimationTiming.cpp.
  extern template struct SpecifiedType<CommaSeparated<SmallList<specified::SingleAnimationDuration, 0>>>;
  extern template struct SpecifiedType<
    CommaSeparated<SmallList<specified::SingleAnimationIterationCount, 0>>>;
}

#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Range.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/PrimitiveNumericOrKeyword.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // <single-animation-duration> = auto | <time [0,∞]>
  // https://drafts.csswg.org/css-animations-2/#animation-duration
  using SingleAnimationDuration = PrimitiveNumericOrKeyword<Time<NonNegative>, keywords::Auto>;

  // <single-animation-iteration-count> = infinite | <number [0,∞]>
  // https://drafts.csswg.org/css-animations-1/#typedef-single-animation-iteration-count
  using SingleAnimationIterationCount = PrimitiveNumericOrKeyword<Number<NonNegative>, keywords::Infinite>;
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationDuration> = true;

  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationIterationCount> = true;

  // Instantiated in SingleAnimationTiming.cpp.
  extern template struct SpecifiedType<specified::SingleAnimationDuration>;
  extern template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationDuration>>;
  extern template struct SpecifiedType<specified::SingleAnimationIterationCount>;
  extern template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationIterationCount>>;
}

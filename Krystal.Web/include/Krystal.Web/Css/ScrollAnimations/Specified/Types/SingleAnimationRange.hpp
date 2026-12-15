#pragma once

#include "Krystal.Web/Css/ScrollAnimations/Specified/Types/NamedAnimationRange.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  // <single-animation-range-[start|end]> = normal | <length-percentage> | <timeline-range-name>
  //                                        <length-percentage>?
  // https://drafts.csswg.org/scroll-animations-1/#propdef-animation-range-start
  /// @brief What `animation-range-start` and `animation-range-end` take.
  struct SingleAnimationRange : OneOf<keywords::Normal, LengthPercentage<>, NamedAnimationRange>
  {
    using OneOf::OneOf;

    /// @brief The range's name (`normal` included), if it has one.
    KRYS_NODISCARD KeywordId NameKeyword() const noexcept;
  };
}

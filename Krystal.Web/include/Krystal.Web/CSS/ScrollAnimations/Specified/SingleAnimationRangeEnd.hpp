#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Specified/Types/SingleAnimationRange.hpp"
#include "Krystal.Web/CSS/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  /// @brief An item of `animation-range-end`.
  /// @see https://drafts.csswg.org/scroll-animations-1/#propdef-animation-range-end
  struct SingleAnimationRangeEnd : SingleAnimationRange
  {
    KRYS_NODISCARD bool operator==(const SingleAnimationRangeEnd &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::SingleAnimationRangeEnd>
  {
    KRYS_NODISCARD Maybe<specified::SingleAnimationRangeEnd>
      operator()(TokenRange &, PropertyParserState &, const NumberParsingOptions &) noexcept;
  };
}

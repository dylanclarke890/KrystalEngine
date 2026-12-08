#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  /// @brief An item of `animation-range-end`.
  // https://drafts.csswg.org/scroll-animations-1/#propdef-animation-range-end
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

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationRangeEnd> = true;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SingleAnimationRangeEnd);

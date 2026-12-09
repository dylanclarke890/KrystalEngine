#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  /// @brief An item of `animation-range-start`.
  // https://drafts.csswg.org/scroll-animations-1/#propdef-animation-range-start
  struct SingleAnimationRangeStart : SingleAnimationRange
  {
    KRYS_NODISCARD bool operator==(const SingleAnimationRangeStart &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::SingleAnimationRangeStart>
  {
    KRYS_NODISCARD Maybe<specified::SingleAnimationRangeStart>
      operator()(TokenRange &, PropertyParserState &, const NumberParsingOptions &) noexcept;
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationRangeStart> = true;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SingleAnimationRangeStart);

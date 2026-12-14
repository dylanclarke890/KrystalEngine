#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"

namespace krys::web::css::specified
{
  // <'contain-intrinsic-width'> = auto? [ none | <length [0,∞]> ]
  // https://drafts.csswg.org/css-sizing-4/#propdef-contain-intrinsic-width
  /// @brief Each of the `contain-intrinsic-*` longhands' value.
  struct ContainIntrinsicSize : Sequence<Maybe<keywords::Auto>, Variant<keywords::None, Length<NonNegative>>>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const Maybe<keywords::Auto> &Auto() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Variant<keywords::None, Length<NonNegative>> &Size() const noexcept
    {
      return Get<1>();
    }
  };
}

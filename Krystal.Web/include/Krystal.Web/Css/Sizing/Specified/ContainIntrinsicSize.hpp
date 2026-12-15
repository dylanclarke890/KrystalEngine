#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'contain-intrinsic-width'> = auto? [ none | <length [0,∞]> ]
  /// @see https://drafts.csswg.org/css-sizing-4/#propdef-contain-intrinsic-width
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

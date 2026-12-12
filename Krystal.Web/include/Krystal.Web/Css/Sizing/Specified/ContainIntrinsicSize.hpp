#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'contain-intrinsic-width'> = auto? [ none | <length [0,∞]> ]
  // https://drafts.csswg.org/css-sizing-4/#propdef-contain-intrinsic-width
  /// @brief Each of the `contain-intrinsic-*` longhands' value.
  struct ContainIntrinsicSize
  {
    Maybe<keywords::Auto> Auto;
    Variant<keywords::None, Length<NonNegative>> Size;

    KRYS_NODISCARD bool operator==(const ContainIntrinsicSize &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const ContainIntrinsicSize &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Auto;
    }
    else if constexpr (I == 1)
    {
      return value.Size;
    }
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::ContainIntrinsicSize> : ParseParts<specified::ContainIntrinsicSize>
  {
  };

  template <>
  struct Serialise<specified::ContainIntrinsicSize> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::ContainIntrinsicSize, 2)

#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"
#include "Krystal.Web/Graphics/Geometry/RectEdges.hpp"

namespace krys::web::css::specified
{
  // <border-image-outset-value> = <length [0,∞]> | <number [0,∞]>
  /// @note The number is before the length so that 0 is parsed as one.
  using BorderImageOutsetValue = Variant<Number<NonNegative>, Length<NonNegative>>;

  // <'border-image-outset'> = [ <length [0,∞]> | <number [0,∞]> ]{1,4}
  // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-outset
  /// @brief Also `mask-border-outset`'s value.
  struct BorderImageOutset
  {
    SpaceSeparated<Coalescing<RectEdges<BorderImageOutsetValue>>> Values;

    KRYS_NODISCARD bool operator==(const BorderImageOutset &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(BorderImageOutset, Values);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::BorderImageOutset> : ParseParts<specified::BorderImageOutset>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::BorderImageOutset);

#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/WidthAndHeight.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Coalescing.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // stretch | repeat | round | space
  using BorderImageRepeatRule =
    Variant<keywords::Stretch, keywords::Repeat, keywords::Round, keywords::Space>;

  // <'border-image-repeat'> = [ stretch | repeat | round | space ]{1,2}
  // https://drafts.csswg.org/css-backgrounds/#propdef-border-image-repeat
  /// @brief Also `mask-border-repeat`'s value: the horizontal rule, then the vertical one.
  struct BorderImageRepeat
  {
    SpaceSeparated<Coalescing<WidthAndHeight<BorderImageRepeatRule>>> Values;

    KRYS_NODISCARD bool operator==(const BorderImageRepeat &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(BorderImageRepeat, Values);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::BorderImageRepeat> : ParseParts<specified::BorderImageRepeat>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::BorderImageRepeat);

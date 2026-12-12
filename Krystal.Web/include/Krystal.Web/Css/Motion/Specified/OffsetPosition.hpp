#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'offset-position'> = normal | auto | <position>
  // https://drafts.csswg.org/motion-1/#propdef-offset-position
  struct OffsetPosition
  {
    Variant<keywords::Normal, keywords::Auto, Position> Value;

    KRYS_NODISCARD bool operator==(const OffsetPosition &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(OffsetPosition, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::OffsetPosition> : ParseParts<specified::OffsetPosition>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::OffsetPosition);

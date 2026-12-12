#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/DashedIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'position-anchor'> = auto | <dashed-ident>
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-anchor
  struct PositionAnchor
  {
    Variant<keywords::Auto, DashedIdentifier> Value;

    KRYS_NODISCARD bool operator==(const PositionAnchor &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(PositionAnchor, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::PositionAnchor> : ParseParts<specified::PositionAnchor>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::PositionAnchor);

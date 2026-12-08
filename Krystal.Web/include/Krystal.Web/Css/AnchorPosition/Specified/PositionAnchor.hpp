#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Generic/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css::specified
{
  // <'position-anchor'> = auto | <dashed-ident>
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-anchor
  struct PositionAnchor
  {
    Variant<keywords::Auto, CustomIdentifier> Value;

    KRYS_NODISCARD bool operator==(const PositionAnchor &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(PositionAnchor, Value);
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::PositionAnchor);

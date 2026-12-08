#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Generic/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"

namespace krys::web::css::specified
{
  // <'offset-anchor'> = auto | <position>
  // https://drafts.csswg.org/motion-1/#propdef-offset-anchor
  struct OffsetAnchor
  {
    Variant<keywords::Auto, Position> Value;

    KRYS_NODISCARD bool operator==(const OffsetAnchor &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(OffsetAnchor, Value);
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::OffsetAnchor);

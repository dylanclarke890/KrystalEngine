#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Generic/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Position.hpp"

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

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::OffsetPosition);

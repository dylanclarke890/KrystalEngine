#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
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

namespace krys::web::css
{
  // Instantiated in OffsetPosition.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<specified::OffsetPosition>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::OffsetPosition);

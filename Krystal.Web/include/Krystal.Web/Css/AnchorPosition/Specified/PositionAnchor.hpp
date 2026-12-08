#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"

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

namespace krys::web::css
{
  // Instantiated in PositionAnchor.cpp.
  extern template struct SpecifiedType<specified::PositionAnchor>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::PositionAnchor);

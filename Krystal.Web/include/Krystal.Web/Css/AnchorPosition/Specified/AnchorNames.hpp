#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/SeparatedList.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  // <'anchor-name'> = none | <dashed-ident>#
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-anchor-name
  struct AnchorNames
  {
    Variant<keywords::None, CommaSeparatedList<CustomIdentifier>> Value;

    KRYS_NODISCARD bool operator==(const AnchorNames &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(AnchorNames, Value);
}

namespace krys::web::css
{
  // Instantiated in AnchorNames.cpp.
  extern template struct SpecifiedType<specified::AnchorNames>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::AnchorNames);

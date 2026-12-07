#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Aggregates.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"

namespace krys::web::css::specified
{
  // <'anchor-scope'> = <'timeline-scope'> = none | all | <dashed-ident>#
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-anchor-scope
  struct NameScope
  {
    Variant<keywords::None, keywords::All, CommaSeparatedList<CustomIdentifier>> Value;

    KRYS_NODISCARD bool operator==(const NameScope &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(NameScope, Value);
}

namespace krys::web::css
{
  // Instantiated in NameScope.cpp.
  extern template struct SpecifiedType<specified::NameScope>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::NameScope);

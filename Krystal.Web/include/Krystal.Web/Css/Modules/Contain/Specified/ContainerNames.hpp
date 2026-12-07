#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css::specified
{
  // <'container-name'> = none | <custom-ident>+
  // https://drafts.csswg.org/css-conditional-5/#propdef-container-name
  struct ContainerNames
  {
    Variant<keywords::None, SpaceSeparatedList<CustomIdentifier>> Value;

    KRYS_NODISCARD bool operator==(const ContainerNames &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(ContainerNames, Value);
}

namespace krys::web::css
{
  // Instantiated in ContainerNames.cpp.
  extern template struct SpecifiedType<specified::ContainerNames>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::ContainerNames);

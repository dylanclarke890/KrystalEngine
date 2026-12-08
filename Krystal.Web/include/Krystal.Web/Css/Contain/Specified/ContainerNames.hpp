#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'container-name'> = none | <custom-ident>+
  // https://drafts.csswg.org/css-conditional-5/#propdef-container-name
  struct ContainerNames
  {
    Variant<keywords::None, SpaceSeparated<SmallList<CustomIdentifier, 0>>> Value;

    KRYS_NODISCARD bool operator==(const ContainerNames &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(ContainerNames, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::ContainerNames>
  {
    KRYS_NODISCARD Maybe<specified::ContainerNames> operator()(TokenRange &, PropertyParserState &,
                                                               const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::ContainerNames);

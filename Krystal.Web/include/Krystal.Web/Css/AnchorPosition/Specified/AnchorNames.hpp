#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/DashedIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'anchor-name'> = none | <dashed-ident>#
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-anchor-name
  struct AnchorNames
  {
    Variant<keywords::None, CommaSeparated<SmallList<DashedIdentifier, 0>>> Value;

    KRYS_NODISCARD bool operator==(const AnchorNames &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(AnchorNames, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::AnchorNames> : ParseParts<specified::AnchorNames>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::AnchorNames);

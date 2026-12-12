#pragma once

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/PositionAreaKeywords.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'position-area'> = none | <position-area>
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-area
  struct PositionArea
  {
    Variant<keywords::None, PositionAreaKeywords> Value;

    KRYS_NODISCARD bool operator==(const PositionArea &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(PositionArea, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::PositionArea> : ParseParts<specified::PositionArea>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::PositionArea);

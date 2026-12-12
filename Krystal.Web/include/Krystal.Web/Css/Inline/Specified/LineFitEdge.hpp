#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Inline/Specified/TextEdge.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'line-fit-edge'> = leading | <text-edge>
  // https://drafts.csswg.org/css-inline-3/#propdef-line-fit-edge
  struct LineFitEdge
  {
    Variant<keywords::Leading, TextEdge> Value;

    KRYS_NODISCARD bool operator==(const LineFitEdge &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(LineFitEdge, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::LineFitEdge> : ParseParts<specified::LineFitEdge>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::LineFitEdge);

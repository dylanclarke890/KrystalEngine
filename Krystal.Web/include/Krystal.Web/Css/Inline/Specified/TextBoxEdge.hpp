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
  // <'text-box-edge'> = auto | <text-edge>
  // https://drafts.csswg.org/css-inline-3/#propdef-text-box-edge
  struct TextBoxEdge
  {
    Variant<keywords::Auto, TextEdge> Value;

    KRYS_NODISCARD bool operator==(const TextBoxEdge &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(TextBoxEdge, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::TextBoxEdge> : ParseParts<specified::TextBoxEdge>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::TextBoxEdge);

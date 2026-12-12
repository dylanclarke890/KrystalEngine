#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief `anchors-valid || anchors-visible || no-overflow`.
  struct PositionVisibilityKeywords
      : AnyOf<keywords::AnchorsValid, keywords::AnchorsVisible, keywords::NoOverflow>
  {
    using AnyOf::AnyOf;
  };

  // <'position-visibility'> = always | [ anchors-valid || anchors-visible || no-overflow ]
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-visibility
  struct PositionVisibility
  {
    Variant<keywords::Always, PositionVisibilityKeywords> Value;

    KRYS_NODISCARD bool operator==(const PositionVisibility &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(PositionVisibility, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::PositionVisibility> : ParseParts<specified::PositionVisibility>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::PositionVisibility);

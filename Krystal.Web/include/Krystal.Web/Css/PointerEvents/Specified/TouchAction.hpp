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
  /// @brief `pan-x || pan-y || pinch-zoom`.
  struct TouchActionKeywords : AnyOf<keywords::PanX, keywords::PanY, keywords::PinchZoom>
  {
    using AnyOf::AnyOf;
  };

  // <'touch-action'> = auto | none | [ pan-x || pan-y || pinch-zoom ] | manipulation
  // https://w3c.github.io/pointerevents/#the-touch-action-css-property
  struct TouchAction
  {
    Variant<keywords::Auto, keywords::None, keywords::Manipulation, TouchActionKeywords> Value;

    KRYS_NODISCARD bool operator==(const TouchAction &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(TouchAction, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::TouchAction> : ParseParts<specified::TouchAction>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::TouchAction);

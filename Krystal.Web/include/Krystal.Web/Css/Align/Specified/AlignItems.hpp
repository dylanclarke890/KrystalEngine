#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Align/Specified/Internals/BaselinePosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Internals/PositionWithOverflow.hpp"
#include "Krystal.Web/Css/Align/Specified/Internals/SelfPosition.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief The `align-self` of a box's children that don't set their own.
  // <'align-items'> = normal | stretch | <baseline-position> | <overflow-position>? <self-position>
  // https://drafts.csswg.org/css-align/#propdef-align-items
  struct AlignItems
  {
    Variant<keywords::Normal, keywords::Stretch, BaselinePosition, PositionWithOverflow<SelfPosition>> Value;

    KRYS_NODISCARD bool operator==(const AlignItems &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(AlignItems, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::AlignItems> : ParseParts<specified::AlignItems>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::AlignItems);

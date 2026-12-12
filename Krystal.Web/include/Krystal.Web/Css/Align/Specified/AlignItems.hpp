#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/BaselinePosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/SelfPosition.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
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
    Variant<keywords::Normal, keywords::Stretch, BaselinePosition, PositionalAlignment<SelfPosition>> Value;

    KRYS_NODISCARD bool operator==(const AlignItems &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<specified::AlignItems> : SingleValueTuple<&specified::AlignItems::Value>
  {
  };

  template <>
  struct Parse<specified::AlignItems> : ParseParts<specified::AlignItems>
  {
  };
}

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Align/Specified/Internals/BaselinePosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Internals/ContentDistribution.hpp"
#include "Krystal.Web/Css/Align/Specified/Internals/ContentPosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Internals/PositionWithOverflow.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief How a box's content is aligned in the block axis.
  // <'align-content'> = normal | <baseline-position> | <content-distribution>
  //                     | <overflow-position>? <content-position>
  // https://drafts.csswg.org/css-align/#propdef-align-content
  struct AlignContent
  {
    Variant<keywords::Normal, BaselinePosition, ContentDistribution, PositionWithOverflow<ContentPosition>>
      Value;

    KRYS_NODISCARD bool operator==(const AlignContent &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(AlignContent, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::AlignContent> : ParseParts<specified::AlignContent>
  {
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::AlignContent);

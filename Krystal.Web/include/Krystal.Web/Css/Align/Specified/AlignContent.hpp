#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/BaselinePosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/ContentDistribution.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/ContentPosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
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
    Variant<keywords::Normal, BaselinePosition, ContentDistribution, PositionalAlignment<ContentPosition>>
      Value;

    KRYS_NODISCARD bool operator==(const AlignContent &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<specified::AlignContent> : SingleValueTuple<&specified::AlignContent::Value>
  {
  };

  template <>
  struct Parse<specified::AlignContent> : ParseParts<specified::AlignContent>
  {
  };
}

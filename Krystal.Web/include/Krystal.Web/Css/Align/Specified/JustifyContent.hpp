#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/ContentDistribution.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/ContentPosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ParseParts.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"

namespace krys::web::css::specified
{
  /// @brief How a box's content is aligned in the inline axis.
  // <'justify-content'> = normal | <content-distribution>
  //                       | <overflow-position>? [ <content-position> | left | right ]
  // https://drafts.csswg.org/css-align/#propdef-justify-content
  struct JustifyContent
  {
    OneOf<keywords::Normal, ContentDistribution,
          PositionalAlignment<OneOf<ContentPosition, keywords::Left, keywords::Right>>>
      Value;

    KRYS_NODISCARD bool operator==(const JustifyContent &) const noexcept = default;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<specified::JustifyContent> : SingleValueTuple<&specified::JustifyContent::Value>
  {
  };

  template <>
  struct Parse<specified::JustifyContent> : ParseParts<specified::JustifyContent>
  {
  };
}

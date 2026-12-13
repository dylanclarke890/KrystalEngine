#pragma once

#include "Krystal.Web/Css/Align/Specified/Types/ContentDistribution.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/ContentPosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief How a box's content is aligned in the inline axis.
  // <'justify-content'> = normal | <content-distribution>
  //                       | <overflow-position>? [ <content-position> | left | right ]
  // https://drafts.csswg.org/css-align/#propdef-justify-content
  struct JustifyContent : OneOf<keywords::Normal, ContentDistribution,
                                PositionalAlignment<OneOf<ContentPosition, keywords::Left, keywords::Right>>>
  {
    using OneOf::OneOf;
  };
}

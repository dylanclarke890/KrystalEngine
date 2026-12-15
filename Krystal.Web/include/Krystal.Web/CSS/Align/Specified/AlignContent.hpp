#pragma once

#include "Krystal.Web/CSS/Align/Specified/Types/BaselinePosition.hpp"
#include "Krystal.Web/CSS/Align/Specified/Types/ContentDistribution.hpp"
#include "Krystal.Web/CSS/Align/Specified/Types/ContentPosition.hpp"
#include "Krystal.Web/CSS/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief How a box's content is aligned in the block axis.
  /// @grammar <'align-content'> = normal | <baseline-position> | <content-distribution> | <overflow-position>? <content-position>
  /// @see https://drafts.csswg.org/css-align/#propdef-align-content
  struct AlignContent
      : OneOf<keywords::Normal, BaselinePosition, ContentDistribution, PositionalAlignment<ContentPosition>>
  {
    using OneOf::OneOf;
  };
}

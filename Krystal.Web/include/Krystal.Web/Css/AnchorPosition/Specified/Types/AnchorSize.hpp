#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief Which of the anchor box's sizes `anchor-size()` is: a physical one, or one of the logical ones of
  /// the containing block's or the box's own writing mode.
  /// @grammar <anchor-size> = width | height | block | inline | self-block | self-inline
  /// @see https://drafts.csswg.org/css-anchor-position-1/#typedef-anchor-size
  struct AnchorSize : OneOf<keywords::Width, keywords::Height, keywords::Block, keywords::Inline,
                            keywords::SelfBlock, keywords::SelfInline>
  {
    using OneOf::OneOf;
  };
}

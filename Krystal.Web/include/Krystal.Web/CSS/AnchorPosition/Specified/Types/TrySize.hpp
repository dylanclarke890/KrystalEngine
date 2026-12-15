#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief The size of the inset-modified containing block that the position options are sorted by.
  /// @grammar <try-size> = most-width | most-height | most-block-size | most-inline-size
  /// @see https://drafts.csswg.org/css-anchor-position-1/#typedef-try-size
  struct TrySize
      : OneOf<keywords::MostWidth, keywords::MostHeight, keywords::MostBlockSize, keywords::MostInlineSize>
  {
    using OneOf::OneOf;
  };
}

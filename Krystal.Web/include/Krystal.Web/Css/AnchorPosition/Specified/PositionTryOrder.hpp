#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief The size of the inset-modified containing block that the position options are sorted by.
  // <try-size> = most-width | most-height | most-block-size | most-inline-size
  // https://drafts.csswg.org/css-anchor-position-1/#typedef-try-size
  struct TrySize
      : OneOf<keywords::MostWidth, keywords::MostHeight, keywords::MostBlockSize, keywords::MostInlineSize>
  {
    using OneOf::OneOf;
  };

  /// @brief The order the position options are tried in.
  // <'position-try-order'> = normal | <try-size>
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-position-try-order
  struct PositionTryOrder : OneOf<keywords::Normal, TrySize>
  {
    using OneOf::OneOf;
  };
}

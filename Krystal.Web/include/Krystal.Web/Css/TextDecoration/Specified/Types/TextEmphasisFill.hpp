#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // [ filled | open ]
  struct TextEmphasisFill : OneOf<keywords::Filled, keywords::Open>
  {
    using OneOf::OneOf;
  };
}

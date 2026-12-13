#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'container-type'> = normal | size | inline-size
  // https://drafts.csswg.org/css-contain-3/#propdef-container-type
  struct ContainerType : OneOf<keywords::Normal, keywords::Size, keywords::InlineSize>
  {
    using OneOf::OneOf;
  };
}

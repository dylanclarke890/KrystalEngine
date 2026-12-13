#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'isolation'> = auto | isolate
  // https://www.w3.org/TR/compositing-1/#isolation
  struct Isolation : OneOf<keywords::Auto, keywords::Isolate>
  {
    using OneOf::OneOf;
  };
}

#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'isolation'> = <isolation-mode>
  // <isolation-mode> = auto | isolate
  // https://drafts.csswg.org/compositing-2/#propdef-isolation
  struct Isolation : OneOf<keywords::Auto, keywords::Isolate>
  {
    using OneOf::OneOf;
  };
}

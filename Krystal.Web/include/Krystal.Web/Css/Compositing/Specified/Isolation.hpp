#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'isolation'> = <isolation-mode>
  /// @grammar <isolation-mode> = auto | isolate
  /// @see https://drafts.csswg.org/compositing-2/#propdef-isolation
  struct Isolation : OneOf<keywords::Auto, keywords::Isolate>
  {
    using OneOf::OneOf;
  };
}

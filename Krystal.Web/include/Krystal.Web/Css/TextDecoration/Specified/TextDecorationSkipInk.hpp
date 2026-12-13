#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'text-decoration-skip-ink'> = auto | none | all
  // https://drafts.csswg.org/css-text-decor-4/#propdef-text-decoration-skip-ink
  struct TextDecorationSkipInk : OneOf<keywords::None, keywords::Auto, keywords::All>
  {
    using OneOf::OneOf;
  };
}

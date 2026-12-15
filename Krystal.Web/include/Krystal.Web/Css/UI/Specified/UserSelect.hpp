#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'user-select'> = auto | text | none | contain | all
  /// @see https://drafts.csswg.org/css-ui-4/#propdef-user-select
  // FIXME: Support contain.
  struct UserSelect : OneOf<keywords::Auto, keywords::Text, keywords::None, keywords::All>
  {
    using OneOf::OneOf;
  };
}

#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'input-security'> = auto | none
  /// @see https://drafts.csswg.org/css-forms-1/#propdef-input-security
  struct InputSecurity : OneOf<keywords::Auto, keywords::None>
  {
    using OneOf::OneOf;
  };
}

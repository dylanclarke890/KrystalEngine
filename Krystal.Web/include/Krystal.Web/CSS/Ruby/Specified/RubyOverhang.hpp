#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'ruby-overhang'> = auto | spaces
  /// @see https://drafts.csswg.org/css-ruby-1/#propdef-ruby-overhang
  // FIXME: Take `spaces`, of which `none` is a legacy alias.
  struct RubyOverhang : OneOf<keywords::Auto, keywords::None>
  {
    using OneOf::OneOf;
  };
}

#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'ruby-position'> = [ alternate || [ over | under ] ] | inter-character
  /// @see https://drafts.csswg.org/css-ruby-1/#propdef-ruby-position
  // FIXME: Take `alternate`, the initial value; and support ruby-merge, `separate | merge | auto`.
  struct RubyPosition : OneOf<keywords::Over, keywords::Under, keywords::InterCharacter>
  {
    using OneOf::OneOf;
  };
}

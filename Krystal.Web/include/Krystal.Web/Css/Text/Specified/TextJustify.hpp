#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-justify'> = [ auto | none | inter-word | inter-character | ruby ] || no-compress
  /// @see https://drafts.csswg.org/css-text-4/#propdef-text-justify
  // FIXME: Support ruby and no-compress.
  struct TextJustify : OneOf<keywords::Auto, keywords::None, keywords::InterWord, keywords::InterCharacter>
  {
    using OneOf::OneOf;
  };
}

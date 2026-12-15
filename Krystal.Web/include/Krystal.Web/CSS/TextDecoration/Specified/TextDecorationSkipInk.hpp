#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-decoration-skip-ink'> = auto | none | all
  /// @see https://drafts.csswg.org/css-text-decor-4/#propdef-text-decoration-skip-ink
  // FIXME: Support text-decoration-skip-self, text-decoration-skip-box and
  // text-decoration-skip-spaces, the text-decoration-skip shorthand's other longhands.
  struct TextDecorationSkipInk : OneOf<keywords::None, keywords::Auto, keywords::All>
  {
    using OneOf::OneOf;
  };
}

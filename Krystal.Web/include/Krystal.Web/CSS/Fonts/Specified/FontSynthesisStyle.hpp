#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-synthesis-style'> = auto | none | oblique-only
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-synthesis-style
  // FIXME: Take `oblique-only`; and support font-synthesis-position, `auto | none`, and the font-synthesis
  // shorthand's `oblique-only` and `position`.
  struct FontSynthesisStyle : OneOf<keywords::Auto, keywords::None>
  {
    using OneOf::OneOf;
  };
}

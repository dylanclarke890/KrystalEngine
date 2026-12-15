#pragma once

#include "Krystal.Web/Css/Text/Specified/Types/LetterOrWordSpacing.hpp"

namespace krys::web::css::specified
{
  // <'word-spacing'> = normal | <length-percentage>
  // https://drafts.csswg.org/css-text-4/#propdef-word-spacing
  using WordSpacing = LetterOrWordSpacing;
}

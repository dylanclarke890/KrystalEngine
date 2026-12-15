#pragma once

#include "Krystal.Web/Css/Text/Specified/Types/LetterOrWordSpacing.hpp"

namespace krys::web::css::specified
{
  // <'letter-spacing'> = normal | <length-percentage>
  // https://drafts.csswg.org/css-text-4/#propdef-letter-spacing
  using LetterSpacing = LetterOrWordSpacing;
}

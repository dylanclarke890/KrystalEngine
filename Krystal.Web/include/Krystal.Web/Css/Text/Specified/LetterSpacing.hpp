#pragma once

#include "Krystal.Web/Css/Text/Specified/Types/LetterOrWordSpacing.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'letter-spacing'> = normal | <length-percentage>
  /// @see https://drafts.csswg.org/css-text-4/#propdef-letter-spacing
  using LetterSpacing = LetterOrWordSpacing;
}

#pragma once

#include "Krystal.Web/CSS/Text/Specified/Types/LetterOrWordSpacing.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'word-spacing'> = normal | <length-percentage>
  /// @see https://drafts.csswg.org/css-text-4/#propdef-word-spacing
  using WordSpacing = LetterOrWordSpacing;
}

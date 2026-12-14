#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontWeight.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Pair.hpp"

namespace krys::web::css::specified
{
  // <'font-weight'> = auto | <font-weight-absolute>{1,2}
  // https://drafts.csswg.org/css-fonts-4/#descdef-font-face-font-weight
  // FIXME: Add `auto`, and keywords in a range.
  /// @brief The longer ones are first, as they start with the others.
  using FontFaceWeight =
    Variant<keywords::Normal, keywords::Bold, SpaceSeparated<Pair<FontWeightNumber>>, FontWeightNumber>;
}

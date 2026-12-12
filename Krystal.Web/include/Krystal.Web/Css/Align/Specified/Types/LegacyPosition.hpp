#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief The position that can go with `legacy` in `justify-items`.
  // left | right | center
  // https://drafts.csswg.org/css-align/#valdef-justify-items-legacy
  using LegacyPosition = Variant<keywords::Left, keywords::Right, keywords::Center>;
}

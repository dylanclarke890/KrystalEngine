#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Color/Specified/Color.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // auto | <color>
  /// @brief `accent-color`'s and `caret-color`'s value.
  using ColorOrAuto = Variant<keywords::Auto, Color>;
}

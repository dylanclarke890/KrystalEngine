#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'base-palette'> = light | dark | <integer [0,∞]>
  /// @see https://drafts.csswg.org/css-fonts-4/#descdef-font-palette-values-base-palette
  struct BasePalette : OneOf<keywords::Light, keywords::Dark, Integer<NonNegative>>
  {
    using OneOf::OneOf;
  };
}

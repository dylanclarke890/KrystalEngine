#pragma once

#include "Krystal.Web/Css/Backgrounds/Specified/Types/BackgroundSizeLengths.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief An item of `background-size`.
  /// @grammar <bg-size> = [ <length-percentage [0,∞]> | auto ]{1,2} | cover | contain
  /// @see https://drafts.csswg.org/css-backgrounds-4/#typedef-bg-size
  struct BackgroundSize : OneOf<keywords::Cover, keywords::Contain, BackgroundSizeLengths>
  {
    using OneOf::OneOf;
  };
}

#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/WillChange/Specified/Types/AnimateableFeature.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'will-change'> = auto | <animateable-feature>#
  /// @see https://drafts.csswg.org/css-will-change-1/#propdef-will-change
  struct WillChange : OneOf<keywords::Auto, CommaSeparated<SmallList<AnimateableFeature, 0>>>
  {
    using OneOf::OneOf;
  };
}

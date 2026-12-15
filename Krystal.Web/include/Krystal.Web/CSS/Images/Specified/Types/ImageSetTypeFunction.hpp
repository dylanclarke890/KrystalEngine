#pragma once

#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  /// @grammar type(<string>)
  /// @see https://drafts.csswg.org/css-images-4/#funcdef-image-set-type
  struct ImageSetTypeFunction : Function<keywords::Type, CSSOMString>
  {
  };
}

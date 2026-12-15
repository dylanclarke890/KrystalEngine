#pragma once

#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  /// @grammar type(<string>)
  /// @see https://drafts.csswg.org/css-images-4/#funcdef-image-set-type
  struct ImageSetTypeFunction : Function<keywords::Type, CSSOMString>
  {
  };
}

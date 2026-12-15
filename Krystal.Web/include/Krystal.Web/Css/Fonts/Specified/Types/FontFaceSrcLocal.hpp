#pragma once

#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  /// @grammar local( <font-family-name> )
  /// @see https://drafts.csswg.org/css-fonts-4/#descdef-font-face-src
  struct FontFaceSrcLocal : Function<keywords::Local, CSSOMStringAtom>
  {
  };
}

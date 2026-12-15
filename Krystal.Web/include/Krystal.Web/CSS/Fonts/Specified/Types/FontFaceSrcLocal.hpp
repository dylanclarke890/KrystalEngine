#pragma once

#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Function.hpp"

namespace krys::web::css::specified
{
  /// @grammar local( <font-family-name> )
  /// @see https://drafts.csswg.org/css-fonts-4/#descdef-font-face-src
  struct FontFaceSrcLocal : Function<keywords::Local, CSSOMStringAtom>
  {
  };
}

#pragma once

#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"

namespace krys::web::css::specified
{
  // <'syntax'> = <string>
  // https://drafts.css-houdini.org/css-properties-values-api/#the-syntax-descriptor
  using PropertySyntax = CSSOMStringAtom;
}

#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"

namespace krys::web::css::specified
{
  // <symbol> = <string> | <image> | <custom-ident>
  // https://drafts.csswg.org/css-counter-styles-3/#typedef-symbol
  using CounterStyleSymbol = Variant<CSSOMStringAtom, Image, CustomIdentifier>;
}

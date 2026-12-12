#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'hyphenate-character'> = auto | <string>
  // https://drafts.csswg.org/css-text-4/#propdef-hyphenate-character
  using HyphenateCharacter = Variant<keywords::Auto, CSSOMStringAtom>;
}

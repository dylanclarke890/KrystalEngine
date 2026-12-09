#pragma once

#include "Krystal.Web/Css/Values/Specified/StringOrAuto.hpp"

namespace krys::web::css::specified
{
  // <'hyphenate-character'> = auto | <string>
  // https://drafts.csswg.org/css-text-4/#propdef-hyphenate-character
  using HyphenateCharacter = StringOrAuto;
}

#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Identifiers/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'hyphenate-character'> = auto | <string>
  /// @see https://drafts.csswg.org/css-text-4/#propdef-hyphenate-character
  struct HyphenateCharacter : OneOf<keywords::Auto, CSSOMStringAtom>
  {
    using OneOf::OneOf;
  };
}

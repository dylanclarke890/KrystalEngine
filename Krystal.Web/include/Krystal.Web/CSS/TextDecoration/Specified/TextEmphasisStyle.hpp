#pragma once

#include "Krystal.Web/CSS/TextDecoration/Specified/Types/TextEmphasisStyleKeywords.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-emphasis-style'> = none | [ [ filled | open ] || [ dot | circle | double-circle | triangle | sesame ] ] | <string>
  /// @see https://drafts.csswg.org/css-text-decor-4/#propdef-text-emphasis-style
  struct TextEmphasisStyle : OneOf<keywords::None, TextEmphasisStyleKeywords, CSSOMStringAtom>
  {
    using OneOf::OneOf;
  };
}

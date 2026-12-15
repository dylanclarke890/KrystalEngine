#pragma once

#include "Krystal.Web/Css/TextDecoration/Specified/Types/TextEmphasisStyleKeywords.hpp"
#include "Krystal.Web/Css/Values/Identifiers/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'text-emphasis-style'> = none | [ [ filled | open ] || [ dot | circle | double-circle | triangle |
  //                           sesame ] ] | <string>
  // https://drafts.csswg.org/css-text-decor-4/#propdef-text-emphasis-style
  struct TextEmphasisStyle : OneOf<keywords::None, TextEmphasisStyleKeywords, CSSOMStringAtom>
  {
    using OneOf::OneOf;
  };
}

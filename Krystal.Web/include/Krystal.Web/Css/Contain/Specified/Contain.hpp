#pragma once

#include "Krystal.Web/Css/Contain/Specified/Types/ContainKeywords.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'contain'> = none | strict | content | [ [ size | inline-size ] || layout || style || paint ]
  // https://drafts.csswg.org/css-contain-2/#propdef-contain
  struct Contain : OneOf<keywords::None, keywords::Strict, keywords::Content, ContainKeywords>
  {
    using OneOf::OneOf;
  };
}

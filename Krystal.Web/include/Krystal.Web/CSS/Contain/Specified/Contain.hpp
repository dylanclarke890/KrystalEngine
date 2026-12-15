#pragma once

#include "Krystal.Web/CSS/Contain/Specified/Types/ContainKeywords.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'contain'> = none | strict | content | [ [ size | inline-size ] || layout || style || paint ]
  /// @see https://drafts.csswg.org/css-contain-2/#propdef-contain
  struct Contain : OneOf<keywords::None, keywords::Strict, keywords::Content, ContainKeywords>
  {
    using OneOf::OneOf;
  };
}

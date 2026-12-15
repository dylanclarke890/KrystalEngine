#pragma once

#include "Krystal.Web/Css/Contain/Specified/Types/ContainSize.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar [ size | inline-size ] || layout || style || paint
  /// @see https://drafts.csswg.org/css-contain-2/#propdef-contain
  struct ContainKeywords : AnyOf<ContainSize, keywords::Layout, keywords::Style, keywords::Paint>
  {
    using AnyOf::AnyOf;
  };
}

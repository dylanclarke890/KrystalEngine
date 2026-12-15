#pragma once

#include "Krystal.Web/CSS/Contain/Specified/Types/ContainSize.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar [ size | inline-size ] || layout || style || paint
  /// @see https://drafts.csswg.org/css-contain-2/#propdef-contain
  struct ContainKeywords : AnyOf<ContainSize, keywords::Layout, keywords::Style, keywords::Paint>
  {
    using AnyOf::AnyOf;
  };
}

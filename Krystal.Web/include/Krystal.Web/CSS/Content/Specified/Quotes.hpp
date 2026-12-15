#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Content/Specified/Types/QuotePair.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'quotes'> = auto | none | [ <string> <string> ]+
  /// @see https://drafts.csswg.org/css-content-3/#propdef-quotes
  struct Quotes : OneOf<keywords::Auto, keywords::None, SpaceSeparated<SmallList<QuotePair, 0>>>
  {
    using OneOf::OneOf;
  };
}

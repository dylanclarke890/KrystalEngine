#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'text-combine-upright'> = none | all
  // https://www.w3.org/TR/css-writing-modes-3/#propdef-text-combine-upright
  struct TextCombineUpright : OneOf<keywords::None, keywords::All>
  {
    using OneOf::OneOf;
  };
}

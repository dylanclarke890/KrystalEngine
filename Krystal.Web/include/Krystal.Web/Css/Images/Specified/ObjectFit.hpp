#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'object-fit'> = fill | none | [contain | cover] || scale-down
  // https://drafts.csswg.org/css-images-3/#propdef-object-fit
  struct ObjectFit
      : OneOf<keywords::Fill, keywords::Contain, keywords::Cover, keywords::None, keywords::ScaleDown>
  {
    using OneOf::OneOf;
  };
}

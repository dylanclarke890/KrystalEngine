#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'image-orientation'> = from-image | none | [ <angle> || flip ]
  // FIXME: Add support for `[ <angle> || flip ]`.
  // https://drafts.csswg.org/css-images-3/#propdef-image-orientation
  struct ImageOrientation : OneOf<keywords::FromImage, keywords::None>
  {
    using OneOf::OneOf;
  };
}

#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'image-orientation'> = from-image | none | [ <angle> || flip ]
  /// @see https://drafts.csswg.org/css-images-3/#propdef-image-orientation
  // FIXME: Take `[ <angle> || flip ]`; and support css-images-4's image-resolution.
  struct ImageOrientation : OneOf<keywords::FromImage, keywords::None>
  {
    using OneOf::OneOf;
  };
}

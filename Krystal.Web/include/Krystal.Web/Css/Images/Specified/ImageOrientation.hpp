#pragma once

#include "Krystal.Web/Css/Images/Generic/ImageOrientation.hpp"

namespace krys::web::css::specified
{
  // <'image-orientation'> = from-image | none | [ <angle> || flip ]
  // FIXME: Add support for `[ <angle> || flip ]`.
  // https://drafts.csswg.org/css-images-3/#propdef-image-orientation
  using ImageOrientation = css::ImageOrientation;
}

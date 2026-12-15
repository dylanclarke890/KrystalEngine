#pragma once

#include "Krystal.Web/Css/Masking/Specified/Types/ClipPathShapeAndBox.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"

namespace krys::web::css::specified
{
  // <'clip-path'> = <clip-source> | [ <basic-shape> || <geometry-box> ] | none
  // <clip-source> = <url>
  // https://drafts.csswg.org/css-masking-1/#propdef-clip-path
  struct ClipPath : OneOf<keywords::None, Url, ClipPathShapeAndBox>
  {
    using ShapeAndBox = ClipPathShapeAndBox;

    using OneOf::OneOf;
  };
}

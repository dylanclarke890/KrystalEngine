#pragma once

#include "Krystal.Web/CSS/Masking/Specified/Types/ClipPathShapeAndBox.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/CSS/Values/Specified/Url.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'clip-path'> = <clip-source> | [ <basic-shape> || <geometry-box> ] | none
  /// @grammar <clip-source> = <url>
  /// @see https://drafts.csswg.org/css-masking-1/#propdef-clip-path
  struct ClipPath : OneOf<keywords::None, Url, ClipPathShapeAndBox>
  {
    using ShapeAndBox = ClipPathShapeAndBox;

    using OneOf::OneOf;
  };
}

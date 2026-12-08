#pragma once

#include "Krystal.Web/Css/Transforms/Generic/TransformBox.hpp"

namespace krys::web::css::specified
{
  // <'transform-box'> = content-box | border-box | fill-box | stroke-box | view-box
  // https://drafts.csswg.org/css-transforms-1/#propdef-transform-box
  using TransformBox = css::TransformBox;
}

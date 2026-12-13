#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'mask-type'> = luminance | alpha
  // https://drafts.csswg.org/css-masking-1/#propdef-mask-type
  struct MaskType : OneOf<keywords::Luminance, keywords::Alpha>
  {
    using OneOf::OneOf;
  };
}

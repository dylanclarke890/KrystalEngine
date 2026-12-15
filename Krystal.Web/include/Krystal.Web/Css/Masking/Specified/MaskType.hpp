#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'mask-type'> = luminance | alpha
  /// @see https://drafts.csswg.org/css-masking-1/#propdef-mask-type
  struct MaskType : OneOf<keywords::Luminance, keywords::Alpha>
  {
    using OneOf::OneOf;
  };
}

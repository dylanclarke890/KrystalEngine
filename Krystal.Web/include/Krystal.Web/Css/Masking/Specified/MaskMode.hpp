#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <masking-mode> = alpha | luminance | match-source
  /// @see https://drafts.csswg.org/css-masking-1/#typedef-masking-mode
  struct MaskMode : OneOf<keywords::Alpha, keywords::Luminance, keywords::MatchSource>
  {
    using OneOf::OneOf;
  };
}

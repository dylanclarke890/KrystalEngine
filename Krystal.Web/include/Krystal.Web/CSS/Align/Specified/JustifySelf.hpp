#pragma once

#include "Krystal.Web/CSS/Align/Specified/Types/BaselinePosition.hpp"
#include "Krystal.Web/CSS/Align/Specified/Types/JustifySelfPosition.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief How a box is aligned in its container, in the inline axis.
  /// @grammar <'justify-self'> = auto | <overflow-position>? [ normal | <self-position> | left | right ] | stretch | <baseline-position> | anchor-center
  /// @see https://drafts.csswg.org/css-align/#propdef-justify-self
  /// @see https://drafts.csswg.org/css-anchor-position-1/#valdef-justify-self-anchor-center
  struct JustifySelf : OneOf<keywords::Auto, JustifySelfPosition, keywords::Stretch, BaselinePosition,
                             keywords::AnchorCenter>
  {
    using OneOf::OneOf;
  };
}

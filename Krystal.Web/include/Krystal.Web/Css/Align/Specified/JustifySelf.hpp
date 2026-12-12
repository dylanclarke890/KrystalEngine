#pragma once

#include "Krystal.Web/Css/Align/Specified/Types/BaselinePosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/SelfPosition.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <overflow-position>? [ normal | <self-position> | left | right ]
  struct JustifySelfPosition
      : PositionalAlignment<OneOf<keywords::Normal, SelfPosition, keywords::Left, keywords::Right>>
  {
    using PositionalAlignment::PositionalAlignment;
  };

  /// @brief How a box is aligned in its container, in the inline axis.
  // <'justify-self'> = auto | <overflow-position>? [ normal | <self-position> | left | right ]
  //                    | stretch | <baseline-position> | anchor-center
  // https://drafts.csswg.org/css-align/#propdef-justify-self
  // https://drafts.csswg.org/css-anchor-position-1/#valdef-justify-self-anchor-center
  struct JustifySelf : OneOf<keywords::Auto, JustifySelfPosition, keywords::Stretch, BaselinePosition,
                             keywords::AnchorCenter>
  {
    using OneOf::OneOf;
  };
}

#pragma once

#include "Krystal.Web/Css/Align/Specified/Types/BaselinePosition.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/PositionalAlignment.hpp"
#include "Krystal.Web/Css/Align/Specified/Types/SelfPosition.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <overflow-position>? [ normal | <self-position> ]
  using AlignSelfPositioned = PositionalAlignment<OneOf<keywords::Normal, SelfPosition>>;

  /// @brief How a box is aligned in its container, in the block axis.
  // <'align-self'> = auto | <overflow-position>? [ normal | <self-position> ] | stretch | <baseline-position>
  //                  | anchor-center
  // https://drafts.csswg.org/css-align/#propdef-align-self
  // https://drafts.csswg.org/css-anchor-position-1/#valdef-justify-self-anchor-center
  struct AlignSelf : OneOf<keywords::Auto, AlignSelfPositioned, keywords::Stretch, BaselinePosition,
                           keywords::AnchorCenter>
  {
    using OneOf::OneOf;

    using Positioned = AlignSelfPositioned;
  };
}

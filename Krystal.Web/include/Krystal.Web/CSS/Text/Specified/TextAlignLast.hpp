#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-align-last'> = auto | start | end | left | right | center | justify | match-parent
  /// @see https://drafts.csswg.org/css-text-3/#propdef-text-align-last
  struct TextAlignLast : OneOf<keywords::Auto, keywords::Start, keywords::End, keywords::Left,
                               keywords::Right, keywords::Center, keywords::Justify, keywords::MatchParent>
  {
    using OneOf::OneOf;
  };
}

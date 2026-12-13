#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'text-align'> = start | end | left | right | center | justify | match-parent
  // https://drafts.csswg.org/css-text-3/#propdef-text-align
  struct TextAlign : OneOf<keywords::Start, keywords::End, keywords::Left, keywords::Right, keywords::Center,
                           keywords::Justify, keywords::MatchParent, keywords::InternalLeft,
                           keywords::InternalRight, keywords::InternalCenter, keywords::InternalThCenter>
  {
    using OneOf::OneOf;
  };
}

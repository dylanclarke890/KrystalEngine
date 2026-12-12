#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'text-align'> = start | end | left | right | center | justify | match-parent
  // https://drafts.csswg.org/css-text-3/#propdef-text-align
  using TextAlign = Variant<keywords::Start, keywords::End, keywords::Left, keywords::Right, keywords::Center,
                            keywords::Justify, keywords::MatchParent, keywords::InternalLeft,
                            keywords::InternalRight, keywords::InternalCenter, keywords::InternalThCenter>;
}

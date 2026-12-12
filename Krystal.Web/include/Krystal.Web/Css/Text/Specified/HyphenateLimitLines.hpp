#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumericVariant.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'hyphenate-limit-lines'> = no-limit | <integer [0,∞]>
  // https://drafts.csswg.org/css-text-4/#propdef-hyphenate-limit-lines
  using HyphenateLimitLines = NumericVariant<Integer<NonNegative>, keywords::NoLimit>;
}

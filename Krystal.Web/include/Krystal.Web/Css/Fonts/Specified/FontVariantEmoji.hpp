#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'font-variant-emoji'> = normal | text | emoji | unicode
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-variant-emoji
  using FontVariantEmoji = Variant<keywords::Normal, keywords::Text, keywords::Emoji, keywords::Unicode>;
}

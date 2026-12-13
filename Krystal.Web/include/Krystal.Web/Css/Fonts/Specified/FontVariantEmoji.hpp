#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'font-variant-emoji'> = normal | text | emoji | unicode
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-variant-emoji
  struct FontVariantEmoji : OneOf<keywords::Normal, keywords::Text, keywords::Emoji, keywords::Unicode>
  {
    using OneOf::OneOf;
  };
}

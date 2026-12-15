#pragma once

#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-variant-emoji'> = normal | text | emoji | unicode
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-variant-emoji
  struct FontVariantEmoji : OneOf<keywords::Normal, keywords::Text, keywords::Emoji, keywords::Unicode>
  {
    using OneOf::OneOf;
  };
}

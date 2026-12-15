#pragma once

#include "Krystal.Web/CSS/TextDecoration/Specified/Types/TextDecorationLineKeywords.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-decoration-line'> = none | [ underline || overline || line-through || blink ] | spelling-error | grammar-error
  /// @see https://drafts.csswg.org/css-text-decor-4/#propdef-text-decoration-line
  struct TextDecorationLine
      : OneOf<keywords::None, keywords::SpellingError, keywords::GrammarError, TextDecorationLineKeywords>
  {
    using OneOf::OneOf;
  };
}

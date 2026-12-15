#pragma once

#include "Krystal.Web/Css/TextDecoration/Specified/Types/TextDecorationLineKeywords.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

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

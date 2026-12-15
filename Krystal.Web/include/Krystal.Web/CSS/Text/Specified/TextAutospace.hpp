#pragma once

#include "Krystal.Web/CSS/Text/Specified/Types/TextAutospaceKeywords.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'text-autospace'> = normal | auto | no-autospace | [ ideograph-alpha || ideograph-numeric ]
  /// @see https://drafts.csswg.org/css-text-4/#propdef-text-autospace
  // FIXME: <autospace> is `no-autospace | [ ideograph-alpha || ideograph-numeric || punctuation ] ||
  // [ insert | replace ]`: take punctuation, insert and replace; and support text-autospace-size.
  struct TextAutospace : OneOf<keywords::Normal, keywords::Auto, keywords::NoAutospace, TextAutospaceKeywords>
  {
    using OneOf::OneOf;
  };
}

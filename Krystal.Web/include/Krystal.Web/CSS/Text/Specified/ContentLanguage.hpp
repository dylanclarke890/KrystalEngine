#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief The language of an element's content, from its `lang` attribute; `auto` if it isn't known.
  /// @see https://drafts.csswg.org/css-text-3/#content-language
  struct ContentLanguage : OneOf<keywords::Auto, CSSOMStringAtom>
  {
    using OneOf::OneOf;
  };
}

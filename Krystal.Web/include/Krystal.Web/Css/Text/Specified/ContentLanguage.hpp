#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/String.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief The language of an element's content, from its `lang` attribute; `auto` if it isn't known.
  // https://drafts.csswg.org/css-text-3/#content-language
  using ContentLanguage = Variant<keywords::Auto, CSSOMStringAtom>;
}

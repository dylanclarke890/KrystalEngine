#pragma once

#include "Krystal.Web/Css/Values/Specified/StringOrAuto.hpp"

namespace krys::web::css::specified
{
  /// @brief The language of an element's content, from its `lang` attribute; `auto` if it isn't known.
  // https://drafts.csswg.org/css-text-3/#content-language
  using ContentLanguage = StringOrAuto;
}

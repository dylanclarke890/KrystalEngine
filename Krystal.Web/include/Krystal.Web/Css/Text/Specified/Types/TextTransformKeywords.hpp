#pragma once

#include "Krystal.Web/Css/Text/Specified/Types/TextTransformCase.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `[ capitalize | uppercase | lowercase ] || full-width || full-size-kana`.
  struct TextTransformKeywords : AnyOf<TextTransformCase, keywords::FullWidth, keywords::FullSizeKana>
  {
    using AnyOf::AnyOf;
  };
}

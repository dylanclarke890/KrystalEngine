#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'text-justify'> = auto | none | inter-word | inter-character | distribute
  // https://www.w3.org/TR/css-text-3/#text-justify
  using TextJustify = Variant<keywords::Auto, keywords::None, keywords::InterWord, keywords::InterCharacter,
                              keywords::Distribute>;
}

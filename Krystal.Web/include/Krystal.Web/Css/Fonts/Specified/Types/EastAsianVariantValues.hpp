#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <east-asian-variant-values> = jis78 | jis83 | jis90 | jis04 | simplified | traditional
  struct EastAsianVariantValues : OneOf<keywords::Jis78, keywords::Jis83, keywords::Jis90, keywords::Jis04,
                                        keywords::Simplified, keywords::Traditional>
  {
    using OneOf::OneOf;
  };
}

#pragma once

#include "Krystal.Web/Css/Fonts/Specified/Types/FontVariantAlternatesFeatures.hpp"
#include "Krystal.Web/Css/Values/Generic/Indirect.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  // <'font-variant-alternates'> = normal | [ stylistic(<feature-value-name>) || historical-forms ||
  //                               styleset(<feature-value-name>#) || character-variant(<feature-value-name>#)
  //                               || swash(<feature-value-name>) || ornaments(<feature-value-name>) ||
  //                               annotation(<feature-value-name>) ]
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-variant-alternates
  /// @brief The features are held on the heap: they're rare, and would make it eight times bigger.
  struct FontVariantAlternates : OneOf<keywords::Normal, Indirect<FontVariantAlternatesFeatures>>
  {
    using OneOf::OneOf;
  };
}

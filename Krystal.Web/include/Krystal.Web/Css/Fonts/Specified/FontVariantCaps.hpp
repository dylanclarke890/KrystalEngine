#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'font-variant-caps'> = normal | small-caps | all-small-caps | petite-caps | all-petite-caps | unicase | titling-caps
  /// @see https://drafts.csswg.org/css-fonts-4/#propdef-font-variant-caps
  struct FontVariantCaps
      : OneOf<keywords::Normal, keywords::SmallCaps, keywords::AllSmallCaps, keywords::PetiteCaps,
              keywords::AllPetiteCaps, keywords::Unicase, keywords::TitlingCaps>
  {
    using OneOf::OneOf;
  };
}

#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <'font-variant-caps'> = normal | small-caps | all-small-caps | petite-caps | all-petite-caps | unicase |
  // titling-caps
  // https://drafts.csswg.org/css-fonts-4/#propdef-font-variant-caps
  using FontVariantCaps =
    Variant<keywords::Normal, keywords::SmallCaps, keywords::AllSmallCaps, keywords::PetiteCaps,
            keywords::AllPetiteCaps, keywords::Unicase, keywords::TitlingCaps>;
}

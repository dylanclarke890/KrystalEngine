#pragma once

#include "Krystal.Web/CSS/Fonts/Specified/Types/CommonLigValues.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/ContextualAltValues.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/DiscretionaryLigValues.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/HistoricalLigValues.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `<common-lig-values> || <discretionary-lig-values> || <historical-lig-values> ||
  /// <contextual-alt-values>`.
  struct FontVariantLigaturesKeywords
      : AnyOf<CommonLigValues, DiscretionaryLigValues, HistoricalLigValues, ContextualAltValues>
  {
    using AnyOf::AnyOf;
  };
}

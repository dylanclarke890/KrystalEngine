#pragma once

#include "Krystal.Web/Css/Fonts/Specified/Types/CommonLigValues.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/ContextualAltValues.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/DiscretionaryLigValues.hpp"
#include "Krystal.Web/Css/Fonts/Specified/Types/HistoricalLigValues.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"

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

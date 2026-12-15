#pragma once

#include "Krystal.Web/CSS/Fonts/Specified/Types/NumericFigureValues.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/NumericFractionValues.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/Types/NumericSpacingValues.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `<numeric-figure-values> || <numeric-spacing-values> || <numeric-fraction-values> || ordinal ||
  /// slashed-zero`.
  struct FontVariantNumericKeywords : AnyOf<NumericFigureValues, NumericSpacingValues, NumericFractionValues,
                                            keywords::Ordinal, keywords::SlashedZero>
  {
    using AnyOf::AnyOf;
  };
}

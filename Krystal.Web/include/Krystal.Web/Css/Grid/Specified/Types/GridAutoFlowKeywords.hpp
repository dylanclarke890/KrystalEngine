#pragma once

#include "Krystal.Web/Css/Grid/Specified/Types/GridAutoFlowDirection.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"

namespace krys::web::css::specified
{
  /// @brief `[ row | column ] || dense`.
  struct GridAutoFlowKeywords : AnyOf<GridAutoFlowDirection, keywords::Dense>
  {
    using AnyOf::AnyOf;
  };
}

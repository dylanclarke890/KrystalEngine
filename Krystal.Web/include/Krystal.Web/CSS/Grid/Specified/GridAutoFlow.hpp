#pragma once

#include "Krystal.Web/CSS/Grid/Specified/Types/GridAutoFlowKeywords.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief With `normal`, the initial value, which is non-standard: css-grid-2's initial value is `row`.
  /// @grammar <'grid-auto-flow'> = [ row | column ] || dense
  /// @see https://drafts.csswg.org/css-grid-2/#propdef-grid-auto-flow
  // FIXME: Drop `normal` once grid lanes' direction has a standard property (css-grid-3 leaves it TBD).
  struct GridAutoFlow : OneOf<keywords::Normal, GridAutoFlowKeywords>
  {
    using OneOf::OneOf;
  };
}

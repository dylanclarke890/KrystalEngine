#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Generic/ListOrNone.hpp"
#include "Krystal.Web/Css/Values/Identifiers/DashedIdentifier.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  /// @brief The names a box can be found by as an anchor.
  /// @grammar <'anchor-name'> = none | <anchor-name>#, where <anchor-name> = <dashed-ident>
  /// @see https://drafts.csswg.org/css-anchor-position-1/#propdef-anchor-name
  struct AnchorName : ListOrNone<CommaSeparated<SmallList<DashedIdentifier, 0>>>
  {
    using ListOrNone::ListOrNone;
  };
}

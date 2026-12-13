#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Generic/DashedIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief The names a box can be found by as an anchor.
  // <'anchor-name'> = none | <anchor-name>#, where <anchor-name> = <dashed-ident>
  // https://drafts.csswg.org/css-anchor-position-1/#propdef-anchor-name
  struct AnchorName : OneOf<keywords::None, CommaSeparated<SmallList<DashedIdentifier, 0>>>
  {
    using OneOf::OneOf;
  };
}

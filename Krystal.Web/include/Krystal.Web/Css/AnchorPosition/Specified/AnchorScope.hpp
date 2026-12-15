#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Identifiers/DashedIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief The anchor names that a box's subtree keeps to itself.
  /// @grammar <'anchor-scope'> = none | all | <anchor-name>#, where <anchor-name> = <dashed-ident>
  /// @see https://drafts.csswg.org/css-anchor-position-1/#propdef-anchor-scope
  struct AnchorScope : OneOf<keywords::None, keywords::All, CommaSeparated<SmallList<DashedIdentifier, 0>>>
  {
    using OneOf::OneOf;
  };
}

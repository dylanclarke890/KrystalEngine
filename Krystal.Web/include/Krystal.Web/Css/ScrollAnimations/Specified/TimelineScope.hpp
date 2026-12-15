#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Identifiers/DashedIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @brief The timeline names that a box's subtree keeps to itself.
  /// @grammar <'timeline-scope'> = none | all | <dashed-ident>#
  /// @see https://drafts.csswg.org/scroll-animations-1/#propdef-timeline-scope
  struct TimelineScope : OneOf<keywords::None, keywords::All, CommaSeparated<SmallList<DashedIdentifier, 0>>>
  {
    using OneOf::OneOf;
  };
}

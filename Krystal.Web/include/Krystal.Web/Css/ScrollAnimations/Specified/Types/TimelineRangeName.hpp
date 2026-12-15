#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <timeline-range-name> = cover | contain | entry | exit | entry-crossing | exit-crossing
  /// @see https://drafts.csswg.org/scroll-animations-1/#typedef-timeline-range-name
  // FIXME: Take `scroll`.
  struct TimelineRangeName : OneOf<keywords::Cover, keywords::Contain, keywords::Entry, keywords::Exit,
                                   keywords::EntryCrossing, keywords::ExitCrossing>
  {
    using OneOf::OneOf;
  };
}

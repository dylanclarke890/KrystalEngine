#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Specified/SingleViewTimelineInset.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'view-timeline-inset'> = [ [ auto | <length-percentage> ]{1,2} ]#
  /// @see https://drafts.csswg.org/scroll-animations-1/#propdef-view-timeline-inset
  using ViewTimelineInset = CommaSeparated<SmallList<SingleViewTimelineInset, 0>>;
}

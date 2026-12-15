#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Specified/Types/TimelineRangeName.hpp"
#include "Krystal.Web/CSS/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/Number.hpp"

namespace krys::web::css::specified
{
  /// @brief `<timeline-range-name> <length-percentage>?`: the offset is left out when it's the edge's default
  /// (0% for the start, 100% for the end).
  struct NamedAnimationRange : Sequence<TimelineRangeName, Maybe<LengthPercentage<>>>
  {
    using Sequence::Sequence;

    KRYS_NODISCARD const TimelineRangeName &Name() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD const Maybe<LengthPercentage<>> &Offset() const noexcept
    {
      return Get<1>();
    }
  };
}

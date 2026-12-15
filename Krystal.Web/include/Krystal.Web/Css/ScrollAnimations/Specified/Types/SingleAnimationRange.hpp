#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/Sequence.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Traits/OptionalLike.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <timeline-range-name> = cover | contain | entry | exit | entry-crossing | exit-crossing
  // https://drafts.csswg.org/scroll-animations-1/#typedef-timeline-range-name
  struct TimelineRangeName : OneOf<keywords::Cover, keywords::Contain, keywords::Entry, keywords::Exit,
                                   keywords::EntryCrossing, keywords::ExitCrossing>
  {
    using OneOf::OneOf;
  };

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

  // <single-animation-range-[start|end]> = normal | <length-percentage> | <timeline-range-name>
  //                                        <length-percentage>?
  // https://drafts.csswg.org/scroll-animations-1/#propdef-animation-range-start
  /// @brief What `animation-range-start` and `animation-range-end` take.
  struct SingleAnimationRange : OneOf<keywords::Normal, LengthPercentage<>, NamedAnimationRange>
  {
    using OneOf::OneOf;

    /// @brief The range's name (`normal` included), if it has one.
    KRYS_NODISCARD KeywordId NameKeyword() const noexcept;
  };
}

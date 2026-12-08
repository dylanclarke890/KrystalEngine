#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Generic/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"

namespace krys::web::css::specified
{
  // <timeline-range-name> = cover | contain | entry | exit | entry-crossing | exit-crossing
  // https://drafts.csswg.org/scroll-animations-1/#typedef-timeline-range-name
  using TimelineRangeName = Variant<keywords::Cover, keywords::Contain, keywords::Entry, keywords::Exit,
                                    keywords::EntryCrossing, keywords::ExitCrossing>;

  /// @brief `<timeline-range-name> <length-percentage>?`: the offset is left out when it's the edge's default
  /// (0% for the start, 100% for the end).
  struct NamedAnimationRange
  {
    TimelineRangeName Name;
    Maybe<LengthPercentage<>> Offset;

    KRYS_NODISCARD bool operator==(const NamedAnimationRange &) const noexcept = default;
  };

  template <size_t I>
  KRYS_NODISCARD const auto &get(const NamedAnimationRange &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Name;
    }
    else if constexpr (I == 1)
    {
      return value.Offset;
    }
  }

  // <single-animation-range-[start|end]> = normal | <length-percentage> | <timeline-range-name>
  //                                        <length-percentage>?
  // https://drafts.csswg.org/scroll-animations-1/#propdef-animation-range-start
  /// @brief An item of `animation-range-start` or `animation-range-end`.
  struct SingleAnimationRange
  {
    Variant<keywords::Normal, LengthPercentage<>, NamedAnimationRange> Value;

    KRYS_NODISCARD bool operator==(const SingleAnimationRange &) const noexcept = default;

    /// @brief The range's name (`normal` included), if it has one.
    KRYS_NODISCARD ValueId NameKeyword() const noexcept;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(SingleAnimationRange, Value);
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<specified::NamedAnimationRange> : SerialiseSeparated<ValueSeparator::Space>
  {
  };
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::SingleAnimationRange> = true;

  // Instantiated in SingleAnimationRange.cpp, with the serialisation and visitation of the types it holds.
  extern template struct SpecifiedType<CommaSeparated<SmallList<specified::SingleAnimationRange, 0>>>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::specified::NamedAnimationRange, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SingleAnimationRange);

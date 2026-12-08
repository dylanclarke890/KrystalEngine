#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Generic/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css::specified
{
  // <single-scroll-timeline-name> = none | <dashed-ident>
  // https://drafts.csswg.org/scroll-animations-1/#scroll-timeline-name
  struct SingleScrollTimelineName
  {
    Variant<keywords::None, CustomIdentifier> Value;

    KRYS_NODISCARD bool operator==(const SingleScrollTimelineName &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(SingleScrollTimelineName, Value);
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::SingleScrollTimelineName> = true;

  // Instantiated in SingleScrollTimelineName.cpp.
  extern template struct SpecifiedType<CommaSeparated<SmallList<specified::SingleScrollTimelineName, 0>>>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SingleScrollTimelineName);

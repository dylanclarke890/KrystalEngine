#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/Conformance.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/SeparatedList.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Internals/Types.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueId.hpp"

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
  extern template struct SpecifiedType<CommaSeparatedList<specified::SingleScrollTimelineName>>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SingleScrollTimelineName);

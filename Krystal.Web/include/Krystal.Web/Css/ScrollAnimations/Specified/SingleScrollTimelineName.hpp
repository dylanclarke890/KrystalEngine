#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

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
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::SingleScrollTimelineName>
  {
    KRYS_NODISCARD Maybe<specified::SingleScrollTimelineName>
      operator()(TokenRange &, PropertyParserState &, const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SingleScrollTimelineName);

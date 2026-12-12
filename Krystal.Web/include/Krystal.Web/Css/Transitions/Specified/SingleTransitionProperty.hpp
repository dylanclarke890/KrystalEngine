#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Generic/PropertyIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/ListItem.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  /// @brief A known property is its id; an unknown one, its identifier.
  // <single-transition-property> = all | <custom-ident>, and the transition shorthand's `none`
  // https://drafts.csswg.org/css-transitions-1/#single-transition-property
  struct SingleTransitionProperty
  {
    Variant<keywords::All, keywords::None, PropertyIdentifier, CustomIdentifier> Value;

    KRYS_NODISCARD bool operator==(const SingleTransitionProperty &) const noexcept = default;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(SingleTransitionProperty, Value);
}

namespace krys::web::css
{
  template <>
  constexpr inline bool IsListItem<specified::SingleTransitionProperty> = true;
}

namespace krys::web::css::traits
{
  template <>
  struct Parse<specified::SingleTransitionProperty>
  {
    KRYS_NODISCARD Maybe<specified::SingleTransitionProperty>
      operator()(TokenRange &, PropertyParserState &, const NumberParsingOptions &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SingleTransitionProperty);

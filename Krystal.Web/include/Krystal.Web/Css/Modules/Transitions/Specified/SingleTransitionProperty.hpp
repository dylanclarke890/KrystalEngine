#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"
#include "Krystal.Web/Css/Values/SpecifiedType.hpp"
#include "Krystal.Web/Css/Values/Types.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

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

  // Instantiated in SingleTransitionProperty.cpp.
  extern template struct SpecifiedType<specified::SingleTransitionProperty>;
  extern template struct SpecifiedType<CommaSeparatedList<specified::SingleTransitionProperty>>;
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::specified::SingleTransitionProperty);
